// SPDX-License-Identifier: MPL-2.0
// The backup page's hooks for upstream interchange (app/web/backup/upstream.js): tools/make_pages.py inlines this after
// upstream.js and adds publish and chosen to EXTRAS, and patches fm1-base's page to call them (backup_tools).
//   publish(image, sections) -> {file, extra: [{suffix, data}], note(name)}: a whole backup as upstream LOOM-8 reads it,
//     with a .loom8clips companion only for fork-only data. Lossless or nothing: the pair must rebuild the original
//     here, or the file is LOOM-8's own (private v4) format, as before, with a note on why.
//   chosen(files) -> a File-like {name, arrayBuffer()}: one backup as it is (upstream v2, private v3/v4), or a .loom8
//     with its .loom8clips put back together; a stale companion or a companion alone throws in plain words.
const UPSTREAM_PAGE = (() => {
  const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
  const plain = (s) => String(s).replace(/[.]$/, "");

  async function publish(image, sections) {
    const original = UPSTREAM.join(image, sections.map(({ tag, data }) => ({ tag, data })));
    try {
      const r = await UPSTREAM.exportBackup(original);
      if (r.companion && !same(await UPSTREAM.importBackup(r.file, r.companion), original))
        throw new Error("the companion would not rebuild the backup exactly");
      const lost = r.lost;
      return {
        file: r.file,
        extra: r.companion ? [{ suffix: "clips", data: r.companion }] : [],
        note: (name) => r.companion
          ? `Upstream LOOM-8 can restore ${name}; it gets the nearest equivalent of ${lost.join("; ")}. ` +
            `Keep ${name}clips beside it: choose both files when you restore here, and everything comes back exactly.`
          : "Upstream LOOM-8 can restore it too.",
      };
    } catch (e) {
      return { file: original, extra: [], note: () => `It is in LOOM-8's own format, which upstream LOOM-8 can't open (${plain(e.message)}).` };
    }
  }

  const sectionTags = (bytes) => { try { return UPSTREAM.split(bytes).sections.map((s) => s.tag); } catch (_) { return []; } };
  const asFile = (name, get) => ({ name, arrayBuffer: async () => (await get()).buffer });

  function chosen(files) {
    files = Array.from(files);
    if (files.length > 2) return asFile(`${files.length} files`, async () => { throw new Error("Choose one backup, or a .loom8 file together with its .loom8clips."); });
    const read = async () => Promise.all(files.map(async (f) => ({ f, b: new Uint8Array(await f.arrayBuffer()) })));
    if (files.length === 1) return asFile(files[0].name, async () => {
      const [{ b }] = await read();
      if (sectionTags(b).includes("LPUB"))
        throw new Error("This is a .loom8clips companion. Choose it together with its .loom8 file (select both).");
      return b;
    });
    return asFile(files.map((f) => f.name).join(" + "), async () => {
      const both = await read(), comp = both.filter((x) => sectionTags(x.b).includes("LPUB"));
      if (comp.length !== 1) throw new Error("Choose one backup, or a .loom8 file together with its .loom8clips.");
      const pub = both.find((x) => x !== comp[0]);
      try { return await UPSTREAM.importBackup(pub.b, comp[0].b); }
      catch (e) {
        if (e.stale) throw new Error(`${comp[0].f.name} was made for a different or since-changed ${pub.f.name}, so it can't bring back ` +
          `LOOM-8's own data. To restore ${pub.f.name} as upstream left it, choose it by itself.`);
        throw e;
      }
    });
  }
  return { publish, chosen };
})();
