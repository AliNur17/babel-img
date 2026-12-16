// Same scheme as src/babel.c: an image's folder path (e.g. "AB\!X") is hashed
// with cyrb128 to seed sfc32, whose 32-bit outputs, little-endian, are the
// 1280x1720 bitmap's pixel bytes, bottom row first, blue-green-red.
const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'()+,-;=@[]^_`{}~";
const W = 1280, H = 1720, FOLDERS = 7;

function pixelWords(seed) {
  let h1 = 1779033703, h2 = 3144134277, h3 = 1013904242, h4 = 2773480762;
  for (let i = 0; i < seed.length; i++) {
    const k = seed.charCodeAt(i);
    h1 = h2 ^ Math.imul(h1 ^ k, 597399067);
    h2 = h3 ^ Math.imul(h2 ^ k, 2869860233);
    h3 = h4 ^ Math.imul(h3 ^ k, 951274213);
    h4 = h1 ^ Math.imul(h4 ^ k, 2716044179);
  }
  h1 = Math.imul(h3 ^ (h1 >>> 18), 597399067);
  h2 = Math.imul(h4 ^ (h2 >>> 22), 2869860233);
  h3 = Math.imul(h1 ^ (h3 >>> 17), 951274213);
  h4 = Math.imul(h2 ^ (h4 >>> 19), 2716044179);
  h1 ^= h2 ^ h3 ^ h4; h2 ^= h1; h3 ^= h1; h4 ^= h1;
  const words = new Uint32Array(W * 3 * H / 4);
  let a = h1, b = h2, c = h3, d = h4;
  for (let i = 0; i < words.length; i++) {
    const t = (a + b | 0) + d | 0;
    d = d + 1 | 0;
    a = b ^ b >>> 9;
    b = c + (c << 3) | 0;
    c = (c << 21 | c >>> 11) + t | 0;
    words[i] = t;
  }
  return words;
}

// The folder path of image n in library order: 0 is "AA\AA\AA\AA\AA\AA\AA", 1 ends "\AB".
function seedAt(n) {
  const A = ALPHABET.length, names = [];
  for (let i = 0; i < FOLDERS; i++, n = Math.floor(n / (A * A))) {
    const d = n % (A * A);
    names.unshift(ALPHABET[d / A | 0] + ALPHABET[d % A]);
  }
  return names.join("\\");
}

console.assert(pixelWords("")[0] === 495173323, "image generator differs from babel.exe");
