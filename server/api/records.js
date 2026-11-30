'use strict';

const { json, readJson, handleOptions, logError } = require('../lib/http');
const { query, withTransaction } = require('../lib/db');

const HEX64 = /^[0-9a-fA-F]{64}$/;
const UUID = /^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[1-5][0-9a-fA-F]{3}-[89abAB][0-9a-fA-F]{3}-[0-9a-fA-F]{12}$/;
const BASE64 = /^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}(?:==)?|[A-Za-z0-9+/]{3}=?)?$/;
const MAX_RECORDS = 500;

function isBase64(value, allowEmpty) {
  if (typeof value !== 'string') return false;
  if (value.length === 0) return !!allowEmpty;
  return BASE64.test(value);
}

function isValidRecord(record) {
  return !!record && typeof record === 'object' &&
    UUID.test(record.id) &&
    isBase64(record.ciphertext, true) &&
    isBase64(record.nonce, false) &&
    Number.isSafeInteger(record.updatedAt) && record.updatedAt >= 0 &&
    (typeof record.deleted === 'boolean' || record.deleted === 0 || record.deleted === 1);
}

module.exports = async function (req, res) {
  try {
    if (handleOptions(req, res)) return;

    const header = req.headers['x-account-id'];
    const accountId = Array.isArray(header) ? header[0] : header;
    if (typeof accountId !== 'string' || !HEX64.test(accountId)) {
      json(res, 401, { error: 'unauthorized' });
      return;
    }

    if (req.method === 'GET') {
      const url = new URL(req.url || '/', 'http://localhost');
      const sinceRaw = url.searchParams.get('since');
      let since = 0;
      if (sinceRaw !== null && sinceRaw !== '') {
        if (!/^\d+$/.test(sinceRaw) || !Number.isSafeInteger(Number(sinceRaw))) {
          json(res, 400, { error: 'invalid since' });
          return;
        }
        since = Number(sinceRaw);
      }

      // Take the watermark BEFORE the SELECT so rows written during the query
      // have updated_at > watermark and will be picked up by the next sync.
      const serverTime = Date.now();
      const rows = await query(
        `SELECT record_id AS id, ciphertext, nonce, updated_at, deleted
           FROM records
          WHERE account_id = $1 AND updated_at > $2
          ORDER BY updated_at ASC`,
        [accountId, since]
      );

      json(res, 200, {
        records: rows.map((row) => ({
          id: row.id,
          ciphertext: row.ciphertext == null ? '' : Buffer.from(row.ciphertext).toString('base64'),
          nonce: row.nonce == null ? '' : Buffer.from(row.nonce).toString('base64'),
          updatedAt: Number(row.updated_at),
          deleted: row.deleted === true || row.deleted === 1
        })),
        serverTime
      });
      return;
    }

    if (req.method === 'POST') {
      let body;
      try {
        body = await readJson(req);
      } catch (err) {
        json(res, err.status || 400, { error: 'invalid JSON body' });
        return;
      }

      if (!body || !Array.isArray(body.records) ||
          body.records.length > MAX_RECORDS ||
          !body.records.every(isValidRecord)) {
        json(res, 400, { error: 'invalid records payload' });
        return;
      }

      const applied = await withTransaction(async (connection) => {
        let count = 0;
        for (const record of body.records) {
          const existing = await connection.query(
            'SELECT updated_at FROM records WHERE account_id = $1 AND record_id = $2 FOR UPDATE',
            [accountId, record.id]
          );

          const values = [
            Buffer.from(record.ciphertext, 'base64'),
            Buffer.from(record.nonce, 'base64'),
            record.updatedAt,
            !!record.deleted
          ];

          if (existing.rows.length === 0) {
            await connection.query(
              `INSERT INTO records
                 (account_id, record_id, ciphertext, nonce, updated_at, deleted)
               VALUES ($1, $2, $3, $4, $5, $6)`,
              [accountId, record.id, ...values]
            );
            count++;
          } else if (record.updatedAt > Number(existing.rows[0].updated_at)) {
            await connection.query(
              `UPDATE records
                  SET ciphertext = $1, nonce = $2, updated_at = $3, deleted = $4
                WHERE account_id = $5 AND record_id = $6`,
              [...values, accountId, record.id]
            );
            count++;
          }
          // Equal or older timestamps are ignored (last write wins).
        }
        return count;
      });

      json(res, 200, { ok: true, applied, serverTime: Date.now() });
      return;
    }

    json(res, 405, { error: 'method not allowed' });
  } catch (err) {
    logError('api/records', err);
    json(res, err && err.status ? err.status : 500, { error: 'request failed' });
  }
};
