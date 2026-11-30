'use strict';

const http = require('http');
const { json } = require('./lib/http');
const { close } = require('./lib/db');

const PORT = Number(process.env.PORT || 3000);
const ROUTES = new Set(['health', 'account', 'records']);

const server = http.createServer(async (req, res) => {
  try {
    const url = new URL(req.url || '/', 'http://localhost');
    const match = /^\/api\/([A-Za-z0-9_-]+)\/?$/.exec(url.pathname);
    if (!match || !ROUTES.has(match[1])) {
      json(res, 404, { error: 'not found' });
      return;
    }
    const handler = require('./api/' + match[1]);
    await handler(req, res);
  } catch (err) {
    if (!res.writableEnded) {
      json(res, err && err.status ? err.status : 500, { error: 'request failed' });
    }
  }
});

server.listen(PORT, () => {
  console.log(`passwdmgr API listening on http://localhost:${PORT}`);
});

function shutdown() {
  server.close(async () => {
    try {
      await close();
    } catch (_) {
      // Nothing else to clean up.
    }
    process.exit(0);
  });
}

process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
