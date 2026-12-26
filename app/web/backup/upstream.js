// SPDX-License-Identifier: MPL-2.0
// The backup page's upstream interchange: a JavaScript port of tools/export_upstream.py (with tools/upstream_slot.c,
// its C helper) and tools/import_upstream.py, byte for byte. A complete standard backup becomes an upstream LM8B v2
// image (upstream LOOM-8 restores it) and, only when the project holds fork-only data, a companion (.loom8clips): the
// fork's original image plus an LPUB section with the SHA-256 of the upstream image. join() puts the two back
// together exactly; a companion made for another or since-changed upstream file is refused. LAYOUT is the firmware's
// struct layout (tests/host/upstream_layout.c prints it; tests/host/upstream_web.mjs checks both, and checks this
// file's output against the Python exporter's). tools/make_pages.py inlines it into the backup page.
const UPSTREAM = (() => {
  const L = {
    HEAD: 67, TRKLEN: 5172, S_FORMAT: 4, S_ENTRY_MODE: 18, S_FIXED_VEL: 19, S_TEMPO: 20, S_NEW_STOCK: 22, S_SCENE: 30,
    S_RSV: 32, TRK_SIZE: 396, MUSIC: 72140, P_PAT: 0, TPAT_SIZE: 12, TP_NST: 0, TP_SCALE: 1, P_LANE: 63968,
    LANE_SIZE: 70, L_USED: 0, L_TRK: 2, L_PAT: 3, L_PARAM: 4, L_VAL: 6, P_SCENE: 70688, SCENE_SIZE: 26, SC_PAT: 0,
    SC_LEAD: [10, 1, 5], SC_TRIM: [17, 3, 5], P_SONG: 71520, SG_LEN: 0, SG_METER: 2, SG_ENDS: 3, SG_SLOT: 4,
    SLOT_SIZE: 2, SL_SCENE: [0, 0, 5], SL_REP: [1, 0, 7], P_MOD: 71892, MODPAT_SIZE: 2, P_MOD_TIME: 71940,
    P_TCOND: 72132, TCOND_SIZE: 8, NSEQT: 10, NPATT: 8, NSCENE: 32, NSONG: 64, NLANE: 96, NTRK: 8, NALLTRK: 13,
    NDRUM: 11, PAGE_STEPS: 64, PAT_STEPS: 256, NQUART: 4, SONG_BARS: 64, SONG_AUTO: 127, LANE_CLIPS: 112,
    LANE_MOD: 64, MODT_MST: 13, LANE_CUTS: 96, LANE_CUT: 65532, SONG_CLIP_LEGACY: 128, HELP_CARDS_OFF: 32,
    ENTRY_FIXED: 2, ENTRY_DEFAULT_VEL: 100, TS_HALF: 0, TS_1: 1, TS_16: 8, NTS: 17, MET_44: 0, NMETER: 8,
    TP_ENGINE: 0, TP_E1: 1, TP_CTYPE: 30, DM_SAMPLE: 10, TP_DRUM0: 52, DP_N: 20, DP_MODEL: 0, DP_K1: 1,
    EG_DRUMLINE: 8, EG_SAMPLE: 6, EG_TULLE: 11, EG_SLICE: 7, NENGINE: 15, NEF: 20, NFXPICK: 17, AUX_FX1: 10,
    AUX_FX2: 11, PROJ_MAGIC: 944590668, PROJ_FORMAT: 169, PROJ_FORMAT_STEINWAY: 168, STEINWAY_ROW: 17,
    STEINWAY_PIANO: 5, SMP_NUSER: 32, PROJ_NOBJ: 7, STORE_MAX: 3840,
    HALVES: [1, 2, 4, 6, 8, 10, 12, 16, 32, 14, 18, 20, 22, 24, 26, 28, 30],
    METER_SIX: [16, 12, 20, 24, 28, 12, 14, 24],
  };
  const PART = L.STORE_MAX, PREFIX = L.P_MOD_TIME, LANES = L.P_TCOND, PUBLIC_LEN = PREFIX + L.TCOND_SIZE;
  const CAP = (L.PROJ_NOBJ - 1) * (PART - 4) - 12;
  const PUBLIC_IDS = Array.from({ length: 24 }, (_, i) => i + 1), FAV = 26, PAIR = "LPUB", LEFT = 0xFFFF;
  const EMPTY_FAV = Uint8Array.from([0x4C, 0x46, 0x42, 0x31, ...new Array(32).fill(0)]);   // "LFB1", then 32 zeros

  const fail = (m) => Object.assign(new Error(m), { code: "upstream" });
  const CRC = (() => { const t = new Uint32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; } return t; })();
  function crc32(b, from = 0, to = b.length) { let c = 0xFFFFFFFF; for (let i = from; i < to; i++) c = CRC[(c ^ b[i]) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; }
  const u16 = (b, o) => b[o] | b[o + 1] << 8, u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
  const put16 = (b, o, v) => { b[o] = v & 0xFF; b[o + 1] = v >>> 8 & 0xFF; };
  const put32 = (b, o, v) => { b[o] = v & 0xFF; b[o + 1] = v >>> 8 & 0xFF; b[o + 2] = v >>> 16 & 0xFF; b[o + 3] = v >>> 24 & 0xFF; };
  const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
  const cat = (list) => { const out = new Uint8Array(list.reduce((n, x) => n + x.length, 0)); let at = 0; for (const x of list) { out.set(x, at); at += x.length; } return out; };
  const le32 = (v) => { const b = new Uint8Array(4); put32(b, 0, v); return b; };
  const STREAM = le32(2);
  const ascii = (s) => Uint8Array.from(s, (c) => c.charCodeAt(0));
  const isBackup = (b) => b.length >= 4 && b[0] === 0x4C && b[1] === 0x4D && b[2] === 0x38 && b[3] === 0x42;   // "LM8B"

  // --- the backup container (base/tools/fm1_backup.py: build, parse, split, join)
  function build(objs, flags, version) {
    const head = new Uint8Array(12);
    head.set(ascii("LM8B")); put16(head, 4, version); put16(head, 6, objs.length); put32(head, 8, flags);
    const out = [head, le32(crc32(head))];
    for (const [obj, data] of objs) {
      const rec = new Uint8Array(8);
      put16(rec, 0, obj);
      if (data == null) put16(rec, 2, LEFT); else { put16(rec, 2, data.length); put32(rec, 4, crc32(data)); }
      out.push(rec); if (data) out.push(data);
    }
    const body = cat(out);
    return cat([body, le32(crc32(body))]);
  }
  function parse(image) {
    if (image.length < 20 || !isBackup(image)) throw fail("This is not a LOOM-8 backup.");
    if (u32(image, 12) !== crc32(image, 0, 12)) throw fail("This backup is damaged (its head).");
    const version = u16(image, 4), n = u16(image, 6), flags = u32(image, 8), objs = [];
    let pos = 16;
    for (let i = 0; i < n; i++) {
      if (pos + 8 > image.length) throw fail("This backup is cut short.");
      const obj = u16(image, pos), ln = u16(image, pos + 2), crc = u32(image, pos + 4);
      pos += 8;
      if (ln === LEFT && !crc) { objs.push([obj, null]); continue; }
      if (ln > PART || pos + ln + 4 > image.length) throw fail(`This backup is damaged (part ${obj}: a wrong header).`);
      const data = image.slice(pos, pos + ln);
      if (crc32(data) !== crc) throw fail(`This backup is damaged (part ${obj}: CRC-32).`);
      objs.push([obj, data]);
      pos += ln;
    }
    if (pos + 4 !== image.length || u32(image, pos) !== crc32(image, 0, pos)) throw fail("This backup is damaged (the whole file's CRC-32).");
    return { version, flags, objs };
  }
  function split(file) {
    let pos = 16;
    if (file.length >= 16) {
      const n = u16(file, 6);
      for (let k = 0; k < n && pos + 8 <= file.length; k++) { const ln = u16(file, pos + 2); pos += 8 + (ln === LEFT ? 0 : ln); }
    }
    pos += 4;
    if (pos >= file.length) return { image: file, sections: [] };
    const sections = [];
    for (let at = pos; at < file.length;) {
      if (at + 8 > file.length) throw fail("This backup is damaged (a section after it is cut short).");
      const tag = String.fromCharCode(...file.subarray(at, at + 4)), ln = u32(file, at + 4);
      if (at + 8 + ln + 4 > file.length) throw fail(`This backup is damaged (its section ${tag} is cut short).`);
      const data = file.slice(at + 8, at + 8 + ln);
      if (u32(file, at + 8 + ln) !== crc32(data)) throw fail(`This backup is damaged (its section ${tag}: a byte changed).`);
      sections.push({ tag, data });
      at += 8 + ln + 4;
    }
    return { image: file.slice(0, pos), sections };
  }
  const join = (image, sections) => cat([image, ...sections.flatMap(({ tag, data }) => [ascii(tag), le32(data.length), data, le32(crc32(data))])]);

  // export_upstream.py read_backup: a complete standard v2, v3 or v4 backup -> {parts: Map obj -> bytes, flags, sections}
  function readBackup(data) {
    const { image, sections } = split(data);
    const { version, flags, objs } = parse(image);
    if (![2, 3, 4].includes(version)) throw fail(`unsupported backup version ${version}`);
    const want = version === 2 ? PUBLIC_IDS : [...PUBLIC_IDS, FAV];
    if (objs.length !== want.length || objs.some(([o], i) => o !== want[i])) throw fail(`a backup of another version (${version}, ${objs.length} parts)`);
    const tags = sections.map((s) => s.tag);
    if (objs.some(([, p]) => p == null) || !(tags.length === 0 || (tags.length === 1 && tags[0] === "LSMP")))
      throw fail("incomplete, SD or unknown backup sections; need a complete standard backup");
    return { parts: new Map(objs), flags, sections };
  }

  // --- app/lz.c, exactly (the compressor's choices decide the bytes)
  function lzDecompress(src, out, n) {
    let r = 0, w = 0;
    const get = () => (r < src.length ? src[r++] : -1);
    while (w < n) {
      const c = get();
      if (c < 0) return -1;
      if (c < 0x80) {
        for (let len = c + 1; len; len--) { const b = get(); if (w >= n || b < 0) return -1; out[w++] = b; }
        continue;
      }
      const len = (c & 0x7F) + 3, lo = get(); if (lo < 0) return -1;
      const hi = get(); if (hi < 0) return -1;
      const dist = (lo | hi << 8) + 1;
      if (dist > w || len > n - w) return -1;
      for (let k = 0; k < len; k++, w++) out[w] = out[w - dist];
    }
    return r === src.length ? 0 : -1;
  }
  const head = new Uint16Array(1 << 11);
  const hash = (p, i) => (Math.imul(p[i] << 16 | p[i + 1] << 8 | p[i + 2], 2654435761) >>> 0) >>> 21;
  function lzCompress(inp, n, limit) {
    const out = [];
    let size = 0;
    const put = (bytes) => { if (bytes.length > limit - size) throw fail("too large"); out.push(bytes); size += bytes.length; };
    const cand = (i, h) => { const c = ((i & ~0xFFFF) | head[h]) >>> 0; return c < i ? c : i >= 65536 ? c - 65536 : -1; };
    const matchLen = (c, i) => { let len = 0; while (len < 130 && i + len < n && inp[c + len] === inp[i + len]) len++; return len; };
    const literals = (from, k) => { while (k) { const m = Math.min(k, 128); put(Uint8Array.of(m - 1)); put(inp.slice(from, from + m)); from += m; k -= m; } };
    head.fill(0xFFFF);
    let i = 0, lit = 0;
    while (i < n) {
      let best = 0, dist = 0, len;
      if (i + 3 <= n) {
        const h = hash(inp, i), c = cand(i, h);
        head[h] = i & 0xFFFF;
        if (c !== -1 && i - c <= 65536 && (len = matchLen(c, i)) > best) { best = len; dist = i - c; }
        if (i && (len = matchLen(i - 1, i)) > best) { best = len; dist = 1; }
      }
      if (best < 3) { i++; continue; }
      literals(lit, i - lit);
      put(Uint8Array.of(0x80 | (best - 3), (dist - 1) & 0xFF, (dist - 1) >> 8 & 0xFF));
      for (let k = 1; k < best && i + k + 3 <= n; k++) head[hash(inp, i + k)] = (i + k) & 0xFFFF;
      i += best;
      lit = i;
    }
    literals(lit, i - lit);
    return cat(out);
  }

  // --- tools/upstream_slot.c --flatten: one slot (settings + joined pattern stream) -> upstream's, naming each loss
  const halves = (sc) => L.HALVES[sc < L.NTS ? sc : L.TS_1];
  function publicScale(sc) {
    let best = L.TS_16;
    for (let t = L.TS_HALF; t <= L.TS_16; ++t) if (Math.abs(halves(t) - halves(sc)) < Math.abs(halves(best) - halves(sc))) best = t;
    return best;
  }
  const getBits = (b, o, [off, sh, w]) => b[o + off] >> sh & ((1 << w) - 1);
  const setBits = (b, o, [off, sh, w], v) => { const m = ((1 << w) - 1) << sh; b[o + off] = (b[o + off] & ~m) | (v << sh & m); };

  function slot(input, lost) {
    const S = new Uint8Array(L.HEAD + L.TRKLEN), M = new Uint8Array(L.MUSIC);
    const sv = new DataView(S.buffer), mv = new DataView(M.buffer);
    let at = 0;
    const need = (ok, m) => { if (!ok) throw fail(m); };
    need(input.length >= L.HEAD && u32(input, 0) === L.PROJ_MAGIC, "invalid settings (little-endian host required)");
    S.set(input.subarray(0, L.HEAD)); at = L.HEAD;
    const format = sv.getUint32(L.S_FORMAT, true);
    need([L.PROJ_FORMAT, L.PROJ_FORMAT_STEINWAY, 40, 39].includes(format), `unsupported format ${format}; load and resave in the fork first`);
    need(at + 4 <= input.length, "invalid track length");
    let n = u32(input, at); at += 4;
    need(n <= PART - L.HEAD - 4 && at + n <= input.length, "invalid track length");
    let tracks = input.slice(at, at + n); at += n;
    need(!lzDecompress(tracks, S.subarray(L.HEAD), L.TRKLEN), "invalid compressed data or length");
    const tempo = sv.getUint16(L.S_TEMPO, true);
    need(tempo >= 400 && tempo <= 3000 && S[L.S_SCENE] < L.NSCENE, "invalid project tempo or scene");
    for (let i = 0; i < L.NALLTRK; ++i) {
      const p = L.HEAD + i * L.TRK_SIZE;
      need(i < L.NTRK ? S[p + L.TP_ENGINE] < L.NENGINE : i === L.AUX_FX1 || i === L.AUX_FX2 ? S[p + L.TP_CTYPE] < L.NEF
           : S[p + L.TP_ENGINE] < L.NFXPICK, `invalid engine on track ${i + 1}`);
    }
    need(at + 16 <= input.length, "invalid stream header or length");
    const hdr = [0, 1, 2, 3].map((k) => u32(input, at + 4 * k)); at += 16;
    need(hdr[0] === 2 && hdr[3] <= CAP && at + hdr[3] === input.length, "invalid stream header or length");
    const len = hdr[1];
    need((format === 39 && len === PREFIX) || (format === 40 && (len === PUBLIC_LEN || len === LANES)) ||
         (format >= 40 && len === L.MUSIC), "inconsistent settings and pattern format");
    need(!lzDecompress(input.subarray(at, at + hdr[3]), M, len), "invalid compressed data or length");
    need(crc32(M, 0, len) === hdr[2], "pattern CRC mismatch");

    const lane = (i) => L.P_LANE + i * L.LANE_SIZE;
    const isMod = (o) => M[o + L.L_TRK] >= L.LANE_MOD && M[o + L.L_TRK] <= L.LANE_MOD + L.MODT_MST;
    const tpat = (t, p) => L.P_PAT + (t * L.NPATT + p) * L.TPAT_SIZE;
    const tpSc = (o) => (M[o + L.TP_SCALE] & 15) | (M[o + L.TP_SCALE] & 64) >> 2;
    // project_samples.h: format 168 saves (and untagged private v40 with lane timings) had Steinway B at row 17
    const steinway = format === L.PROJ_FORMAT_STEINWAY || (format <= 40 && len > PUBLIC_LEN);
    if (steinway) {
      const index = (b, o) => { if (b[o] === L.STEINWAY_ROW) b[o] = L.STEINWAY_PIANO; else if (b[o] > L.STEINWAY_ROW && b[o] <= L.STEINWAY_ROW + L.SMP_NUSER) b[o] -= 1; };
      for (let t = 0; t < L.NTRK; ++t) {
        const p = L.HEAD + t * L.TRK_SIZE, eng = S[p + L.TP_ENGINE], kit = eng === L.EG_DRUMLINE;
        if (!kit && eng !== L.EG_SAMPLE && eng !== L.EG_TULLE && eng !== L.EG_SLICE) continue;
        for (let k = 0; k < (kit ? L.NDRUM : 1); ++k) {
          if (kit && S[p + L.TP_DRUM0 + k * L.DP_N + L.DP_MODEL] !== L.DM_SAMPLE) continue;
          const param = kit ? L.TP_DRUM0 + k * L.DP_N + L.DP_K1 : L.TP_E1;
          index(S, p + param);
          for (let i = 0; i < L.NLANE; ++i) {
            const o = lane(i), trk = M[o + L.L_TRK];
            if (!M[o + L.L_USED] || mv.getUint16(o + L.L_PARAM, true) !== param || (trk !== t && trk !== L.LANE_MOD + t)) continue;
            for (let j = 0; j < L.PAGE_STEPS; ++j) index(M, o + L.L_VAL + j);
          }
        }
      }
    }
    // to_public
    const LOST = (ok, what) => { if (!ok) lost.push(what); return !ok; };
    const shared = new Array(L.NPATT).fill(null);
    for (let p = 0; p < L.NPATT; ++p) {
      for (let t = 0; t < L.NSEQT; ++t) {
        const o = tpat(t, p), sc = tpSc(o);
        if (LOST(sc <= L.TS_16, `track ${t + 1} pattern ${p + 1}: private scale`)) {
          const ps = publicScale(sc), dir = (M[o + L.TP_SCALE] >> 4) & 3;
          M[o + L.TP_SCALE] = ((ps & 15) | (ps & 16) << 2 | dir << 4) & 0xFF;
        }
      }
      const mo = L.P_MOD + p * L.MODPAT_SIZE;
      if (LOST(M[mo + 1] <= L.TS_16, `MOD pattern ${p + 1}: private scale`)) M[mo + 1] = publicScale(M[mo + 1]);
    }
    for (let i = 0; i < L.NSCENE; ++i) {
      const o = L.P_SCENE + i * L.SCENE_SIZE;
      if (LOST(!getBits(M, o, L.SC_LEAD) && !getBits(M, o, L.SC_TRIM), `scene ${i + 1}: pickup or trim`)) { setBits(M, o, L.SC_LEAD, 0); setBits(M, o, L.SC_TRIM, 0); }
    }
    const song = L.P_SONG, songLen = M[song + L.SG_LEN];
    need(songLen <= L.NSONG, "invalid song length");
    const meter = M[song + L.SG_METER], bar = L.METER_SIX[meter < L.NMETER ? meter : L.MET_44];
    for (let i = 0; i < songLen; ++i) {
      const o = song + L.SG_SLOT + i * L.SLOT_SIZE, rep = getBits(M, o, L.SL_REP);
      if (LOST(rep && rep <= L.SONG_BARS, `song slot ${i + 1}: AUTO or fractional bar length`)) {
        let v = 1;
        if (rep === L.SONG_AUTO) {
          const sc = L.P_SCENE + (getBits(M, o, L.SL_SCENE) % L.NSCENE) * L.SCENE_SIZE;
          let six = bar;
          for (let t = 0; t < L.NSEQT; ++t) {
            const tp = tpat(t, M[sc + L.SC_PAT + t] % L.NPATT), nst = M[tp + L.TP_NST];
            const k = Math.trunc(((nst || L.PAT_STEPS) * halves(tpSc(tp)) + 1) / 2);
            if (k > six) six = k;
          }
          six = Math.trunc((six + bar - 1) / bar);
          v = six > L.SONG_BARS ? L.SONG_BARS : six;
        }
        setBits(M, o, L.SL_REP, v);
      }
    }
    let clips = 0;
    for (let i = 0; i < L.NLANE; ++i) {
      const o = lane(i);
      if (!M[o + L.L_USED]) continue;
      const trk = M[o + L.L_TRK];
      if (trk === L.LANE_CLIPS) {
        if (!clips++) LOST(false, `CLIPS data in lane ${i + 1}`);
        M.fill(0, o, o + L.LANE_SIZE);
        continue;
      }
      const cuts = trk >= L.LANE_CUTS && trk < L.LANE_CUTS + L.NTRK && mv.getUint16(o + L.L_PARAM, true) === L.LANE_CUT && !M[o + L.L_PAT];
      need(trk < L.NALLTRK || isMod(o) || cuts, `unknown lane ${i + 1}`);
      const page = (M[o + L.L_USED] - 1) & (L.NQUART - 1);
      if (!isMod(o) || page || len < LANES) continue;
      const p = M[o + L.L_PAT] & 7;
      let m = [M[L.P_MOD_TIME + i * 2], M[L.P_MOD_TIME + i * 2 + 1]];
      if (!m[1]) m = [M[L.P_MOD + p * 2], M[L.P_MOD + p * 2 + 1]];
      if (LOST(m[1] >= L.TS_1 && m[1] <= L.TS_16, `MOD lane ${i + 1}: private scale`)) m[1] = m[1] > L.TS_16 ? publicScale(m[1]) : L.TS_1;
      if (LOST(!shared[p] || (shared[p][0] === m[0] && shared[p][1] === m[1]), `MOD pattern ${p + 1}: different lane timings`)) continue;
      shared[p] = m;
    }
    for (let p = 0; p < L.NPATT; ++p) if (shared[p] && shared[p][1]) M.set(shared[p], L.P_MOD + p * 2);
    if (len !== PUBLIC_LEN) {
      M[song + L.SG_ENDS] &= ~L.SONG_CLIP_LEGACY & 0xFF;
      if (len === L.MUSIC) M.copyWithin(L.P_MOD_TIME, L.P_TCOND, L.P_TCOND + L.TCOND_SIZE);
      else M.fill(0, L.P_MOD_TIME, L.P_MOD_TIME + L.TCOND_SIZE);
      const R = L.S_RSV, fixed = S[L.S_FIXED_VEL];
      if ((S[R] & 12) || (S[L.S_NEW_STOCK] & 15) || (S[R + 9] & L.HELP_CARDS_OFF) || S[L.S_ENTRY_MODE] === L.ENTRY_FIXED ||
          (fixed && fixed !== L.ENTRY_DEFAULT_VEL))
        lost.push("fork preferences (CLIPS count-in, new-project template, help cards, step entry)");
      S[R] &= ~12 & 0xFF;
      S[R + 9] = (S[R + 9] & 15) | (S[L.S_NEW_STOCK] & 0xF0);
      S[L.S_NEW_STOCK] = 0;
      S[L.S_ENTRY_MODE] = S[L.S_FIXED_VEL] = 0;
    }
    if (len > PUBLIC_LEN || steinway) {
      try { tracks = lzCompress(S.subarray(L.HEAD), L.TRKLEN, CAP); } catch (_) { throw fail("converted settings too large"); }
      need(tracks.length <= PART - L.HEAD - 4, "converted settings too large");
      n = tracks.length;
    }
    sv.setUint32(L.S_FORMAT, 40, true);
    let packed;
    try { packed = lzCompress(M, PUBLIC_LEN, CAP); } catch (_) { throw fail("public project exceeds six stream objects"); }
    const h = new Uint8Array(16);
    put32(h, 0, 2); put32(h, 4, PUBLIC_LEN); put32(h, 8, crc32(M, 0, PUBLIC_LEN)); put32(h, 12, packed.length);
    return cat([S.subarray(0, L.HEAD), le32(n), tracks, h, packed]);
  }

  // export_upstream.py convert_slot (flattening)
  function convertSlot(parts, lost) {
    const [settings, first, ...rest] = parts;
    if (!parts.some((p) => p && p.length)) return parts;
    if (!settings || !settings.length || !first || first.length < 16) throw fail("missing settings or patterns");
    if (settings.length < 71 || u32(settings, 67) !== settings.length - 71) throw fail("unexpected settings size; load and resave in the fork first");
    const joined = [first];
    let size = first.length, finished = false;
    for (const f of rest) {
      if (!f.length || same(f, STREAM)) { finished = true; continue; }
      if (finished || !same(f.subarray(0, 4), STREAM) || (size - 4) % (PART - 4)) throw fail("invalid continuation");
      joined.push(f.subarray(4)); size += f.length - 4;
    }
    const raw = slot(cat([settings, ...joined]), lost);
    const n = 71 + u32(raw, 67), out = [raw.slice(0, n), raw.slice(n, n + PART)];
    for (let o = n + PART; o < raw.length; o += PART - 4) out.push(cat([STREAM, raw.slice(o, o + PART - 4)]));
    while (out.length < 7) out.push(new Uint8Array(0));
    return out;
  }

  // export_upstream.py convert (flattening): a fork backup -> {file: the upstream backup (its LSMP kept), lost}
  function convert(data) {
    const { parts, flags, sections } = readBackup(data), lost = [];
    const fav = parts.get(FAV);
    if (fav && fav.length && !same(fav, EMPTY_FAV)) lost.push("pattern favorites and library");
    for (let s = 0; s < 3; s++) {
      const ids = Array.from({ length: 7 }, (_, k) => 2 + 7 * s + k), here = [];
      let out;
      try { out = convertSlot(ids.map((i) => parts.get(i)), here); } catch (e) { throw fail(`slot ${s + 1}: ${e.message}`); }
      lost.push(...here.map((w) => `slot ${s + 1}: ${w}`));
      ids.forEach((i, k) => parts.set(i, out[k]));
    }
    if (ids2to24().filter((i) => parts.get(i) && parts.get(i).length).length > 20) throw fail("converted projects and presets exceed the upstream flash pool");
    return { file: join(build(PUBLIC_IDS.map((i) => [i, parts.get(i)]), flags, 2), sections), lost };
  }
  const ids2to24 = () => Array.from({ length: 23 }, (_, i) => i + 2);

  async function sha256(bytes) { return new Uint8Array(await globalThis.crypto.subtle.digest("SHA-256", bytes)); }

  // export_upstream.py split: a fork backup -> {file, companion (null when upstream holds it all), lost}
  async function exportBackup(data) {
    const { file, lost } = convert(data);
    if (!lost.length) return { file, companion: null, lost };
    const { image, sections } = split(data);
    const own = sections.filter((s) => s.tag !== "LSMP" && s.tag !== PAIR);
    return { file, companion: join(image, [...own, { tag: PAIR, data: await sha256(split(file).image) }]), lost };
  }

  // import_upstream.py join: an upstream backup and its companion -> the fork's original (samples from the upstream file)
  async function importBackup(pub, companion) {
    if (!companion) return pub;
    if (!isBackup(pub) || !isBackup(companion)) throw fail("This isn't a .loom8clips companion for a LOOM-8 backup.");
    const digest = await sha256(split(pub).image);
    const { image, sections } = split(companion);
    const pair = sections.filter((s) => s.tag === PAIR);
    if (pair.length !== 1 || !same(pair[0].data, digest)) throw Object.assign(fail("the companion was made for a different or since-changed upstream file"), { stale: true });
    readBackup(image);
    const samples = split(pub).sections.filter((s) => s.tag === "LSMP");
    return join(image, [...sections.filter((s) => s.tag !== PAIR), ...samples]);
  }

  return { LAYOUT: L, exportBackup, importBackup, convert, readBackup, split, join, build, parse, lzCompress, lzDecompress, isBackup };
})();
