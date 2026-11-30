'use strict';

const db = require('../lib/db');

(async () => {
  let failed = false;
  try {
    await db.ensureSchema();
    console.log('Schema ready');
  } catch (err) {
    failed = true;
    // Do not print connection strings or query contents.
    console.error('Migration failed:', err && err.code ? err.code : 'unknown error');
  } finally {
    try {
      await db.close();
    } catch (_) {
      failed = true;
    }
  }
  process.exit(failed ? 1 : 0);
})();
