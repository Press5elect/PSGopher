// The RACK mockups' pictures: node shot.js <folder> <name>... (each <folder>/<name>.html to .png)
// python3 make-mockups.py <folder> <psgopher checkout> writes the HTML; Chromium is Playwright's.
const { chromium } = require('playwright');
(async () => {
  const dir = require('path').resolve(process.argv[2]);
  const b = await chromium.launch();
  const p = await b.newPage({ viewport: { width: 1920, height: 1080 }, deviceScaleFactor: 1 });
  for (const n of process.argv.slice(3)) {
    await p.goto('file://' + dir + '/' + n + '.html');
    await p.waitForTimeout(300);
    await p.screenshot({ path: dir + '/' + n + '.png' });
  }
  await b.close();
})();
