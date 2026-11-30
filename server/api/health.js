'use strict';

const { json, handleOptions, logError } = require('../lib/http');
const { query } = require('../lib/db');

module.exports = async function (req, res) {
  try {
    if (handleOptions(req, res)) return;
    if (req.method !== 'GET') {
      json(res, 405, { ok: false, error: 'method not allowed' });
      return;
    }

    await query('SELECT 1 AS ok');
    json(res, 200, { ok: true, db: 'up' });
  } catch (err) {
    logError('api/health', err);
    json(res, 500, { ok: false, error: 'database error' });
  }
};
