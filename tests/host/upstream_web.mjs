// SPDX-License-Identifier: MPL-2.0
// The backup page's upstream export (app/web/backup/upstream.js) against tools/export_upstream.py and
// tools/import_upstream.py, on the sources tests/host/upstream_interchange.py exports (made by
// tests/host/upstream_web_fixtures.py with the fork's simulator):
//   1. its LAYOUT is the firmware's (tests/host/upstream_layout.c, compiled with $CC)
//   2. each source: the same upstream file, the same companion (or none), the same list of what upstream lacks;
//      a source the exporter refuses, refused here too
//   3. upstream file + companion: the original back, byte for byte; a companion with another upstream file: refused
//   node tests/host/upstream_web.mjs [PYTHON]
import { execFileSync } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const PY = process.argv[2] || process.env.PYTHON || "python3";
const CC = process.env.CC || "cc";
if (!existsSync("app/build/host/loom_host")) { console.log("SKIP upstream web: no app/build/host/loom_host (./build.sh --host)"); process.exit(0); }
const U = new Function(readFileSync("app/web/backup/upstream.js", "utf8") + "\nreturn UPSTREAM;")();

let bad = 0;
const check = (what, ok) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) bad++; };
const same = (a, b) => !!a && !!b && a.length === b.length && a.every((v, i) => v === b[i]);
const dir = mkdtempSync(join(tmpdir(), "loom-upweb-"));
try {
  execFileSync("sh", ["-c", `${CC} -std=c11 -DPLAT_HOST -Iapp -Ibase/include tests/host/upstream_layout.c -o ${dir}/layout`], { stdio: "inherit" });
  const layout = JSON.parse(execFileSync(`${dir}/layout`, { encoding: "utf8" }));
  const diff = Object.keys({ ...layout, ...U.LAYOUT }).filter((k) => JSON.stringify(layout[k]) !== JSON.stringify(U.LAYOUT[k]));
  check(`1. upstream.js's LAYOUT is the firmware's${diff.length ? " (differs: " + diff.join(", ") + ")" : ""}`, !diff.length);

  const report = JSON.parse(execFileSync(PY, ["-B", "tests/host/upstream_web_fixtures.py", dir],
    { encoding: "utf8", maxBuffer: 1 << 26, env: { ...process.env, CC } }).trim().split("\n").at(-1));
  const read = (f) => (existsSync(join(dir, f)) ? Uint8Array.from(readFileSync(join(dir, f))) : null);
  const ups = [];
  for (const r of report) {
    const src = read(`${r.name}.src`);
    let got = null, err = null;
    try { got = await U.exportBackup(src); } catch (e) { err = e; }
    if (r.error) { check(`2. ${r.name}: refused as the exporter refuses it (${r.error})`, !!err); continue; }
    if (err) { check(`2. ${r.name}: ${err.message}`, false); continue; }
    const up = read(`${r.name}.up`), clips = read(`${r.name}.clips`);
    check(`2. ${r.name}: the same upstream file (${up.length} bytes)`, same(got.file, up));
    check(`   ... the same companion (${clips ? clips.length + " bytes" : "none"})`, clips ? same(got.companion, clips) : got.companion === null);
    check(`   ... the same losses (${r.lost.length})`, JSON.stringify(got.lost) === JSON.stringify(r.lost));
    const back = await U.importBackup(got.file, got.companion);
    check("3.  upstream file + companion: the original byte for byte", clips ? same(back, src) : same(back, got.file));
    if (clips) ups.push({ name: r.name, up, clips });
  }
  check("   fork-only sources exercised with companions", ups.length >= 6);
  for (let k = 0; k < ups.length; k++) {
    const other = ups.find((x, j) => j > k && !same(x.up, ups[k].up)) || ups.find((x) => !same(x.up, ups[k].up));   // (two flatten alike)
    let e = null;
    try { await U.importBackup(other.up, ups[k].clips); } catch (x) { e = x; }
    check(`   ${ups[k].name}'s companion with ${other.name}'s upstream file: refused as stale`, !!e && e.stale && /since-changed/.test(e.message));
  }
  const py = execFileSync(PY, ["-c", `import sys; sys.path.insert(0, "tools")\nimport import_upstream as I\n` +
    `d = "${dir}"\nsys.stdout.buffer.write(I.join(open(d + "/guard0.up", "rb").read(), open(d + "/guard0.clips", "rb").read()))`]);
  check("   import_upstream.py and the page rebuild the same file", same(Uint8Array.from(py), await U.importBackup(read("guard0.up"), read("guard0.clips"))));

  // 4. the page's hooks, as tools/make_pages.py assembles EXTRAS (both_extras)
  const js = execFileSync(PY, ["-c", "import sys; sys.path.insert(0, 'tools'); import make_pages; sys.stdout.write(make_pages.both_extras())"],
    { encoding: "utf8", maxBuffer: 1 << 26 });
  const E = new Function(`${js}\nreturn EXTRAS;`)();
  const pub = async (name) => { const { image, sections } = U.split(read(`${name}.src`)); return E.publish(image, sections); };
  let p = await pub("private-samples");
  check("4. the page saves a lossless project as the upstream file alone", same(p.file, read("private-samples.up")) && !p.extra.length);
  p = await pub("guard2");
  check("   ... fork-only data: the upstream file and its .loom8clips", same(p.file, read("guard2.up")) &&
        p.extra.length === 1 && p.extra[0].suffix === "clips" && same(p.extra[0].data, read("guard2.clips")) && /CLIPS/.test(p.note("x.loom8")));
  p = await pub("sd");
  check("   ... what it can't export: the private backup unchanged, said", same(p.file, read("sd.src")) && !p.extra.length && /own format/.test(p.note("x")));
  const file = (name, b) => ({ name, arrayBuffer: async () => Uint8Array.from(b).buffer });
  const open = async (...fs) => { try { return new Uint8Array(await E.chosen(fs).arrayBuffer()); } catch (e) { return e; } };
  let got = await open(file("a.loom8", read("guard2.up")), file("a.loom8clips", read("guard2.clips")));
  check("   a .loom8 with its .loom8clips: the original, samples and all", same(got, read("guard2.src")));
  got = await open(file("a.loom8clips", read("guard2.clips")), file("a.loom8", read("guard2.up")));
  check("   ... in either order", same(got, read("guard2.src")));
  got = await open(file("a.loom8", read("guard2.up")));
  check("   the upstream file alone: as it is", same(got, read("guard2.up")));
  got = await open(file("old.loom8", read("favorites.src")));
  check("   a private v4 backup: as it is", same(got, read("favorites.src")));
  got = await open(file("b.loom8", read("guard0.up")), file("a.loom8clips", read("guard2.clips")));
  check("   a stale companion: refused, offering the upstream file alone", got instanceof Error && /by itself/.test(got.message));
  got = await open(file("a.loom8clips", read("guard2.clips")));
  check("   a companion alone: refused", got instanceof Error && /together/.test(got.message));
} finally {
  rmSync(dir, { recursive: true, force: true });
}
console.log(bad ? `upstream web test FAILED (${bad})` : "upstream web test passed");
process.exit(bad ? 1 : 0);
