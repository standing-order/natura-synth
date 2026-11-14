import { readFileSync, readdirSync, existsSync, mkdirSync, writeFileSync } from 'node:fs';
const lock = JSON.parse(readFileSync('package-lock.json', 'utf8'));
const allowed = new Set(['MIT', 'Apache-2.0', 'ISC', 'BSD-2-Clause', 'BSD-3-Clause', '0BSD', 'OFL-1.1', 'BSL-1.0', 'CC0-1.0']);
const packages = Object.entries(lock.packages).filter(([path]) => path).sort(([a], [b]) => a.localeCompare(b, 'en'));
const rows = [], notices = [];
for (const [path, pkg] of packages) {
  if (!allowed.has(pkg.license)) throw new Error('Unapproved dependency license: ' + path + ': ' + pkg.license);
  const name = path.split('node_modules/').at(-1);
  rows.push(`| ${name} | ${pkg.version} | ${pkg.license} | ${pkg.dev ? 'Development' : 'Runtime/assets'} |`);
  // OS-specific compiler binaries are not shipped. Their SPDX entry remains in
  // the complete lock inventory. Collect portable package notices identically
  // on every CI platform.
  if (pkg.os || !existsSync(path)) continue;
  const files = readdirSync(path).filter(name => /^(licen[cs]e|copying|notice)(\.|$)/i.test(name)).sort();
  for (const file of files) notices.push('===== ' + name + '@' + pkg.version + ' / ' + file + ' =====\n' + readFileSync(path + '/' + file, 'utf8').replace(/\r\n/g, '\n').replace(/[ \t]+$/gm, '').trim());
}
const header = `# Third-party software

Generated from the exact package-lock.json inventory. Run node tools/check-licenses.mjs --write after dependency review.

Full portable npm license/copyright notices are bundled in docs/licenses/npm-notices.txt. OS-specific optional build binaries are inventoried below; they are not distributed with the app.

## Native and development tools

| Component | Version | License / notice |
| --- | --- | --- |
| Catch2 | 3.8.1 | BSL-1.0; Copyright Catch2 authors; docs/licenses/Catch2.txt |
| MTS-ESP client (optional native tuning relay) | f214739b8832e7f297cb9970d0c0efbf783f1462 | 0BSD; Copyright 2021 ODDSound Ltd.; original notices in third_party/mts-esp/libMTSClient.h and .cpp |
| Emscripten | 4.0.23 | MIT / NCSA; Copyright Emscripten authors; compiler includes LLVM Apache-2.0 with LLVM exception |
| CMake | 4.4.4 locally, >=3.24 supported | BSD-3-Clause; Copyright Kitware and contributors |
| Ninja | 1.13.2 locally | Apache-2.0; Copyright Google and contributors |
| ReportLab (PDF authoring only) | 4.4.9 | BSD-3-Clause; Copyright ReportLab Inc.; upstream license in bundled runtime |
| pdfplumber (PDF geometry only) | 0.11.9 | MIT; Copyright pdfplumber contributors; bundled verification tool |
| pypdf (PDF verification only) | 6.10.0 | BSD-3-Clause; Copyright pypdf contributors; bundled authoring tool |
| Sharp (icon/screenshot authoring only) | 0.35.5 | Apache-2.0; Copyright Sharp contributors; bundled authoring tool |
| fontTools (font conversion only) | 4.60.2 | MIT; Copyright fontTools authors; existing OFL fonts retain their original notices |
| Python | >=3.10 | PSF-2.0; Copyright Python Software Foundation |
| NumPy (offline filter design only) | 2.5.4 | BSD-3-Clause; Copyright NumPy Developers |
| SciPy (offline filter design only) | 1.18.1 | BSD-3-Clause; Copyright SciPy Developers |
| Node.js | >=22.12 | MIT and bundled third-party notices; Copyright Node.js contributors |
| Vercel CLI | 65.12.1 | Apache-2.0; Copyright Vercel |
| GitHub checkout / setup-node / upload-artifact actions | v4 | MIT; Copyright GitHub |

These development tools retain their upstream notices in their installations and are not shipped as application assets. The original test tone and all application code are authored for this project. No third-party audio is used.

## Locked npm packages

Every dependency, including transitive and optional packages, has an entry.

| Package | Version | License | Use |
| --- | --- | --- | --- |
`;
const outputs = {
  'THIRD_PARTY.md': header + rows.join('\n') + '\n',
  'docs/licenses/npm-notices.txt': notices.join('\n\n') + '\n',
};
for (const [path, text] of Object.entries(outputs)) {
  if (process.argv.includes('--write')) {
    if (path.includes('/')) mkdirSync(path.slice(0, path.lastIndexOf('/')), { recursive: true });
    writeFileSync(path, text);
  } else if (!existsSync(path) || readFileSync(path, 'utf8') !== text) throw new Error('Dependency inventory is stale: ' + path);
}
if (!existsSync('docs/licenses/Catch2.txt')) throw new Error('Catch2 notice is missing');
console.log('Verified ' + packages.length + ' locked package licenses and portable notices.');
