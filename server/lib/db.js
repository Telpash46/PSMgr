'use strict';

const fs = require('fs');
const { Pool } = require('pg');

// Symbol.for keeps one pool per process even if this module is loaded more than once
// (helpful with warm serverless invocations and bundlers).
const POOL_KEY = Symbol.for('passwdmgr.postgres.pool');
const SCHEMA_KEY = Symbol.for('passwdmgr.postgres.schema');

// Kept in code (not read from disk) so Vercel's function bundle always contains it.
const SCHEMA_STATEMENTS = [
  `CREATE TABLE IF NOT EXISTS accounts (
     account_id CHAR(64) NOT NULL PRIMARY KEY,
     wrapped_key BYTEA,
     wrap_salt BYTEA,
     verifier CHAR(64),
     created_at BIGINT NOT NULL,
     updated_at BIGINT NOT NULL
   )`,
  `CREATE TABLE IF NOT EXISTS records (
     account_id CHAR(64) NOT NULL,
     record_id CHAR(36) NOT NULL,
     ciphertext BYTEA,
     nonce BYTEA,
     updated_at BIGINT NOT NULL,
     deleted BOOLEAN NOT NULL DEFAULT FALSE,
     PRIMARY KEY (account_id, record_id)
   )`,
  `CREATE INDEX IF NOT EXISTS idx_records_sync ON records (account_id, updated_at)`
];

function resolveCa(value) {
  if (typeof value !== 'string' || value.trim() === '') return undefined;
  const trimmed = value.trim();
  if (trimmed.includes('-----BEGIN CERTIFICATE-----')) return trimmed;
  return fs.readFileSync(trimmed, 'utf8');
}

function buildConfig() {
  const raw = process.env.DATABASE_URL;
  if (!raw) throw new Error('DATABASE_URL is not set');

  const url = new URL(raw);
  if (url.protocol !== 'postgres:' && url.protocol !== 'postgresql:') {
    throw new Error('DATABASE_URL must use postgres:// or postgresql://');
  }

  const database = decodeURIComponent(url.pathname.replace(/^\//, ''));
  if (!url.hostname || !url.username || !database) {
    throw new Error('DATABASE_URL must include host, user and database');
  }

  const poolLimit = Number(process.env.DATABASE_POOL_LIMIT || 5);

  // We configure TLS ourselves. Remove our helper params so node-postgres does
  // not try to interpret them as startup parameters.
  const legacySsl = String(url.searchParams.get('ssl') || '').toLowerCase();
  const sslMode = String(
    url.searchParams.get('sslmode') || legacySsl || 'require'
  ).toLowerCase();
  url.searchParams.delete('ssl');
  url.searchParams.delete('sslmode');

  let ssl = false;
  if (sslMode !== 'disable') {
    const ca = resolveCa(process.env.DATABASE_SSL_CA);
    if (ca) {
      // An explicit CA is the strongest option: encrypted and verified.
      ssl = { ca, rejectUnauthorized: true };
    } else {
      // `require` only encrypts. verify-ca/verify-full use the Node trust store.
      ssl = { rejectUnauthorized: sslMode === 'verify-ca' || sslMode === 'verify-full' };
    }
  }

  return {
    connectionString: url.toString(),
    max: Number.isInteger(poolLimit) && poolLimit > 0 ? poolLimit : 5,
    connectionTimeoutMillis: 10000,
    ssl
  };
}

function getPool() {
  if (!globalThis[POOL_KEY]) {
    globalThis[POOL_KEY] = new Pool(buildConfig());
  }
  return globalThis[POOL_KEY];
}

async function ensureSchema() {
  if (globalThis[SCHEMA_KEY]) return globalThis[SCHEMA_KEY];

  const pending = (async () => {
    const pool = getPool();
    for (const statement of SCHEMA_STATEMENTS) {
      await pool.query(statement);
    }
  })();
  globalThis[SCHEMA_KEY] = pending;

  try {
    await pending;
  } catch (err) {
    // Allow a later request to retry instead of caching a failed schema check.
    if (globalThis[SCHEMA_KEY] === pending) delete globalThis[SCHEMA_KEY];
    throw err;
  }
}

async function query(sql, params) {
  await ensureSchema();
  const result = await getPool().query(sql, params || []);
  return result.rows;
}

async function withTransaction(fn) {
  await ensureSchema();
  const client = await getPool().connect();
  try {
    await client.query('BEGIN');
    const result = await fn(client);
    await client.query('COMMIT');
    return result;
  } catch (err) {
    try {
      await client.query('ROLLBACK');
    } catch (_) {
      // Rollback failures must not hide the original error.
    }
    throw err;
  } finally {
    client.release();
  }
}

async function close() {
  const current = globalThis[POOL_KEY];
  if (current) {
    delete globalThis[POOL_KEY];
    delete globalThis[SCHEMA_KEY];
    await current.end();
  }
}

module.exports = {
  // Lazy getter: requiring this module never needs DATABASE_URL until a query runs.
  get pool() {
    return getPool();
  },
  ensureSchema,
  query,
  withTransaction,
  close
};
