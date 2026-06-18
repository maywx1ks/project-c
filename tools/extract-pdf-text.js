const fs = require("fs");
const zlib = require("zlib");

const file = process.argv[2] || "Karta_Pracy_A_Gielda_Kryptowalut.pdf";
const raw = fs.readFileSync(file);
const pdf = raw.toString("latin1");

function decodePdfLiteral(value) {
  let out = "";
  for (let i = 0; i < value.length; i += 1) {
    const ch = value[i];
    if (ch !== "\\") {
      out += ch;
      continue;
    }
    const next = value[++i];
    if (next === "n") out += "\n";
    else if (next === "r") out += "\r";
    else if (next === "t") out += "\t";
    else if (next === "b") out += "\b";
    else if (next === "f") out += "\f";
    else if (next === "(" || next === ")" || next === "\\") out += next;
    else out += next || "";
  }
  return out;
}

function parseCMap(text, map) {
  for (const block of text.matchAll(/beginbfchar([\s\S]*?)endbfchar/g)) {
    for (const pair of block[1].matchAll(/<([0-9A-Fa-f]+)>\s+<([0-9A-Fa-f]+)>/g)) {
      map.set(pair[1].toUpperCase().padStart(4, "0"), String.fromCodePoint(parseInt(pair[2], 16)));
    }
  }
  for (const block of text.matchAll(/beginbfrange([\s\S]*?)endbfrange/g)) {
    for (const range of block[1].matchAll(/<([0-9A-Fa-f]+)>\s+<([0-9A-Fa-f]+)>\s+(?:<([0-9A-Fa-f]+)>|\[([^\]]+)\])/g)) {
      const start = parseInt(range[1], 16);
      const end = parseInt(range[2], 16);
      if (range[3]) {
        const dst = parseInt(range[3], 16);
        for (let code = start; code <= end; code += 1) {
          map.set(code.toString(16).toUpperCase().padStart(4, "0"), String.fromCodePoint(dst + code - start));
        }
      } else {
        const vals = [...range[4].matchAll(/<([0-9A-Fa-f]+)>/g)].map((m) => String.fromCodePoint(parseInt(m[1], 16)));
        vals.forEach((val, idx) => map.set((start + idx).toString(16).toUpperCase().padStart(4, "0"), val));
      }
    }
  }
}

const cmap = new Map();
const streams = [];
for (const match of pdf.matchAll(/stream\r?\n([\s\S]*?)\r?\nendstream/g)) {
  try {
    const inflated = zlib.inflateSync(Buffer.from(match[1], "latin1")).toString("latin1");
    streams.push(inflated);
    if (inflated.includes("begincmap")) parseCMap(inflated, cmap);
  } catch {
    // Ignore image or unsupported streams.
  }
}

function decodeHex(hex) {
  let out = "";
  for (let i = 0; i < hex.length; i += 4) {
    const code = hex.slice(i, i + 4).toUpperCase();
    out += cmap.get(code) || "";
  }
  return out;
}

function extractText(stream) {
  const tokens = [];
  const re = /\((?:\\.|[^\\)])*\)|<([0-9A-Fa-f]{4,})>/g;
  for (const token of stream.matchAll(re)) {
    const value = token[0];
    if (value.startsWith("(")) tokens.push(decodePdfLiteral(value.slice(1, -1)));
    else tokens.push(decodeHex(token[1]));
  }
  return tokens.join("").replace(/\s+\n/g, "\n").replace(/[ \t]{2,}/g, " ");
}

streams.forEach((stream, idx) => {
  const text = extractText(stream);
  if (/[A-Za-zĄąĆćĘęŁłŃńÓóŚśŻżŹź]/.test(text)) {
    console.log(`\n--- PAGE_STREAM ${idx + 1} ---\n`);
    console.log(text);
  }
});
