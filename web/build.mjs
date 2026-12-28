// Vercel build: copies web/site to dist/, adds STL files and, when web/release.json
// exists, downloads that GitHub release so APK and firmware are served from this site.
import { cp, mkdir, readFile, rm, stat, writeFile } from 'node:fs/promises';

const out = 'dist';
await rm(out, { recursive: true, force: true });
await cp('web/site', out, { recursive: true });
await cp('enclosure/premium/stl', `${out}/stl`, { recursive: true });

let release = null;
try {
  release = JSON.parse(await readFile('web/release.json', 'utf8'));
} catch (e) {
  if (e.code !== 'ENOENT') throw e;
}

async function fetchAsset(name, to) {
  const url = `https://github.com/${release.repo}/releases/download/${release.tag}/${name}`;
  const res = await fetch(url);
  if (!res.ok) throw new Error(`Download failed (${res.status}): ${url}`);   // never publish a broken link
  await writeFile(to, Buffer.from(await res.arrayBuffer()));
  return (await stat(to)).size;
}

if (release) {
  const data = {
    version: release.version,
    date: release.date,
    channel: release.channel,
    notesUrl: `https://github.com/${release.repo}/releases/tag/${release.tag}`,
  };
  await mkdir(`${out}/downloads`, { recursive: true });
  data.apk = { url: 'downloads/PocketLab-S3.apk', size: await fetchAsset('PocketLab-S3.apk', `${out}/downloads/PocketLab-S3.apk`) };
  if (release.firmware) {
    await mkdir(`${out}/flash`, { recursive: true });
    data.firmware = {};
    for (const board of ['v11', 'v10']) {
      const bin = `firmware-${board}.bin`;
      const size = await fetchAsset(bin, `${out}/flash/${bin}`);
      const manifest = { name: 'PocketLab S3', version: release.version, new_install_prompt_erase: true,
        builds: [{ chipFamily: 'ESP32-S3', parts: [{ path: bin, offset: 0 }] }] };
      await writeFile(`${out}/flash/manifest-${board}.json`, JSON.stringify(manifest));
      data.firmware[board] = { manifest: `flash/manifest-${board}.json`, size };
    }
  }
  await writeFile(`${out}/release.js`, `window.PL_RELEASE = ${JSON.stringify(data)};\n`);
}
console.log('Built dist/', release ? `with release ${release.tag}` : '(no release yet)');
