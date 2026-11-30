'use strict';

const { createHash, timingSafeEqual } = require('crypto');
const { json, readJson, handleOptions, logError } = require('../lib/http');
const { query } = require('../lib/db');

const HEX64 = /^[0-9a-fA-F]{64}$/;
const BASE64 = /^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}(?:==)?|[A-Za-z0-9+/]{3}=?)?$/;

function isBase64(value, allowEmpty) {
  if (typeof value !== 'string') return false;
  if (value.length === 0) return !!allowEmpty;
  return BASE64.test(value);
}

function isHex(value, maxLength) {
  return typeof value === 'string' &&
    value.length <= maxLength &&
    value.length % 2 === 0 &&
    /^[0-9a-fA-F]*$/.test(value);
}

function verifierMatches(stored, supplied) {
  if (typeof supplied !== 'string' || !isHex(supplied, 64) || supplied.length === 0) return false;
  if (!isHex(stored, 64) || stored.length === 0) return false;

  // Hash both sides so timingSafeEqual always compares equal-length buffers.
  const expected = createHash('sha256').update(Buffer.from(stored, 'hex')).digest();
  const actual = createHash('sha256').update(Buffer.from(supplied, 'hex')).digest();
  return timingSafeEqual(expected, actual);
}

module.exports = async function (req, res) {
  try {
    if (handleOptions(req, res)) return;

    if (req.method === 'PUT') {
      let body;
      try {
        body = await readJson(req);
      } catch (err) {
        json(res, err.status || 400, { ok: false, error: 'invalid JSON body' });
        return;
      }

      const verifier = body && typeof body.verifier === 'string' ? body.verifier : '';
      if (!body || typeof body !== 'object' ||
          !HEX64.test(body.accountId) ||
          !isBase64(body.wrappedKey, verifier === '') ||
          !isBase64(body.wrapSalt, verifier === '') ||
          !isHex(verifier, 64)) {
        json(res, 400, { ok: false, error: 'invalid account payload' });
        return;
      }

      const now = Date.now();
      await query(
        `INSERT INTO accounts
           (account_id, wrapped_key, wrap_salt, verifier, created_at, updated_at)
         VALUES ($1, $2, $3, $4, $5, $6)
         ON CONFLICT (account_id) DO UPDATE SET
           wrapped_key = EXCLUDED.wrapped_key,
           wrap_salt = EXCLUDED.wrap_salt,
           verifier = EXCLUDED.verifier,
           updated_at = EXCLUDED.updated_at`,
        [
          body.accountId,
          Buffer.from(body.wrappedKey, 'base64'),
          Buffer.from(body.wrapSalt, 'base64'),
          verifier === '' ? null : verifier,
          now,
          now
        ]
      );
      json(res, 200, { ok: true });
      return;
    }

    if (req.method === 'GET') {
      const url = new URL(req.url || '/', 'http://localhost');
      const id = url.searchParams.get('id');
      if (!id || !HEX64.test(id)) {
        json(res, 400, { error: 'invalid account id' });
        return;
      }

      const rows = await query(
        'SELECT wrapped_key, wrap_salt, verifier, updated_at FROM accounts WHERE account_id = $1 LIMIT 1',
        [id]
      );
      if (!rows.length) {
        json(res, 200, { found: false });
        return;
      }

      const row = rows[0];
      const storedVerifier = row.verifier == null ? '' : String(row.verifier).trim();
      const hasCloudPassword = storedVerifier.length > 0;
      const header = req.headers['x-verifier'];
      const supplied = Array.isArray(header) ? header[0] : header;
      const mayReadKey = !hasCloudPassword || verifierMatches(storedVerifier, supplied);

      json(res, 200, {
        found: true,
        hasCloudPassword,
        wrapSalt: row.wrap_salt == null ? null : Buffer.from(row.wrap_salt).toString('base64'),
        wrappedKey: mayReadKey && row.wrapped_key != null
          ? Buffer.from(row.wrapped_key).toString('base64')
          : null,
        updatedAt: Number(row.updated_at)
      });
      return;
    }

    json(res, 405, { error: 'method not allowed' });
  } catch (err) {
    logError('api/account', err);
    json(res, err && err.status ? err.status : 500, { error: 'request failed' });
  }
};
