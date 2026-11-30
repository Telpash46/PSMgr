'use strict';

const MAX_BODY_BYTES = 32 * 1024 * 1024;

function applyCors(res) {
  res.setHeader('Access-Control-Allow-Origin', process.env.ALLOWED_ORIGIN || '*');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type, X-Account-Id, X-Verifier');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, PUT, OPTIONS');
}

function json(res, status, obj) {
  res.statusCode = status;
  res.setHeader('Content-Type', 'application/json');
  applyCors(res);
  res.end(JSON.stringify(obj));
}

function readJson(req) {
  return new Promise((resolve, reject) => {
    let raw = '';
    let bytes = 0;
    let settled = false;

    const fail = (err) => {
      if (settled) return;
      settled = true;
      reject(err);
    };

    req.setEncoding('utf8');
    req.on('data', (chunk) => {
      if (settled) return;
      bytes += Buffer.byteLength(chunk);
      if (bytes > MAX_BODY_BYTES) {
        const err = new Error('Payload too large');
        err.status = 413;
        fail(err);
        req.destroy();
        return;
      }
      raw += chunk;
    });
    req.on('end', () => {
      if (settled) return;
      settled = true;
      if (raw.trim() === '') {
        resolve({});
        return;
      }
      try {
        resolve(JSON.parse(raw));
      } catch (_) {
        const err = new Error('Invalid JSON body');
        err.status = 400;
        reject(err);
      }
    });
    req.on('error', fail);
  });
}

function handleOptions(req, res) {
  if (req.method !== 'OPTIONS') return false;
  res.statusCode = 204;
  applyCors(res);
  res.end();
  return true;
}

function errorInfo(err) {
  let message = err && typeof err.message === 'string' ? err.message : String(err);
  // Never write connection strings into Vercel logs.
  message = message.replace(/postgres(?:ql)?:\/\/[^\s]+/gi, '<redacted>');
  return {
    code: err && err.code ? String(err.code) : null,
    message
  };
}

function logError(context, err) {
  console.error(JSON.stringify({ context, ...errorInfo(err) }));
}

module.exports = { json, readJson, handleOptions, logError };
