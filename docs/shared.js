// Shared by index.html and tools/auto-check.mjs (the GitHub Actions auto checker),
// so both judge images and keep progress the same way. Needs babel.js first.

// Auto check: an image is kept when it isn't plain noise. Neighbouring pixels
// in noise are uncorrelated (|r| < 0.005 measured) and it doesn't compress
// (ratio > 1.0); anything picture-like or repetitive fails one of the two.
async function looksStructured(px) {
  const ROW = W * 3;
  let n = 0, sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
  for (let y = 0; y < H; y += 8) {
    for (let i = y * ROW, end = i + ROW - 3; i < end; i++) {
      const a = px[i], b = px[i + 3]; // same channel, next pixel
      n++; sx += a; sy += b; sxx += a * a; syy += b * b; sxy += a * b;
    }
  }
  const mx = sx / n, my = sy / n, vx = sxx / n - mx * mx, vy = syy / n - my * my;
  const corr = vx > 0 && vy > 0 ? (sxy / n - mx * my) / Math.sqrt(vx * vy) : 1; // flat: structured
  const sample = px.subarray(0, 1 << 20);
  const packed = await new Response(new Blob([sample]).stream().pipeThrough(new CompressionStream("deflate-raw"))).arrayBuffer();
  return Math.abs(corr) > 0.05 || packed.byteLength / sample.length < 0.97;
}

// Progress, as kept in the repo's progress.json:
// { viewed, liked, milestones: [[viewed, liked] every MILESTONE images], likes: [liked paths] }
const MILESTONE = 10000, START = "<!-- progress:start -->", END = "<!-- progress:end -->";
const emptyProgress = () => ({ viewed: 0, liked: 0, milestones: [], likes: [] });

// Whoever has viewed further wins the walk; liked paths from both are kept.
function mergeProgress(a, b) {
  if (!b) return a;
  const base = b.viewed > a.viewed ? b : a;
  return { ...base, likes: [...new Set([...a.likes, ...b.likes])] };
}

function progressTable(milestones) {
  const n = x => x.toLocaleString("en-US");
  return milestones.length
    ? "| Viewed | Liked | Passed | Like rate |\n|---:|---:|---:|---:|\n" +
      milestones.map(([v, l]) => `| ${n(v)} | ${n(l)} | ${n(v - l)} | ${(100 * l / v).toFixed(1)}% |\n`).join("")
    : `No milestones yet: the first is at ${n(MILESTONE)} images viewed.\n`;
}

// README.md with its progress section, between the markers, rebuilt.
function withProgress(readme, milestones) {
  const a = readme.indexOf(START), b = readme.indexOf(END);
  if (a < 0 || b < a) throw new Error("README.md has no progress markers");
  const nl = readme.includes("\r\n") ? "\r\n" : "\n";
  return readme.slice(0, a + START.length) + nl + progressTable(milestones).replaceAll("\n", nl) + readme.slice(b);
}

console.assert(progressTable([[10000, 0], [20000, 10000]]).endsWith("| 20,000 | 10,000 | 10,000 | 50.0% |\n"), "progress table");
console.assert(mergeProgress({ viewed: 5, liked: 0, milestones: [], likes: ["a"] },
  { viewed: 9, liked: 1, milestones: [], likes: ["b"] }).likes.join() === "a,b", "merge");
