// Headless Auto check, run by .github/workflows/auto-check.yml: walks the library
// from progress.json's bookmark with the page's own checker, and commits
// progress.json and the README table at every milestone and at the end.
// Local run (commits and pushes!): MINUTES=1 node tools/auto-check.mjs
import fs from "node:fs";
import vm from "node:vm";
import { execFileSync } from "node:child_process";
import { fileURLToPath } from "node:url";

process.chdir(fileURLToPath(new URL("..", import.meta.url)));
for (const f of ["docs/babel.js", "docs/shared.js"]) vm.runInThisContext(fs.readFileSync(f, "utf8"), { filename: f });

const git = (...args) => execFileSync("git", args, { encoding: "utf8" });
const readState = () => fs.existsSync("progress.json") ? JSON.parse(fs.readFileSync("progress.json", "utf8")) : null;

// Merges with what's on GitHub (the page may have pushed meanwhile), then commits and pushes.
function publish(state) {
  for (let attempt = 1; ; attempt++) {
    git("fetch", "-q", "origin", "HEAD");
    git("reset", "-q", "--hard", "FETCH_HEAD");
    state = mergeProgress(state, readState());
    fs.writeFileSync("progress.json", JSON.stringify(state, null, 1) + "\n");
    fs.writeFileSync("README.md", withProgress(fs.readFileSync("README.md", "utf8"), state.milestones));
    if (!git("status", "--porcelain").trim()) return state;
    git("commit", "-qam", `chore: auto check reached ${state.viewed.toLocaleString("en-US")} images viewed`);
    try { git("push", "-q", "origin", "HEAD"); return state; }
    catch (e) { if (attempt === 5) throw e; } // someone pushed in between: merge again
  }
}

const end = Date.now() + (Number(process.env.MINUTES) || 340) * 60e3;
let state = readState() || emptyProgress(), since = state.viewed;
console.log(`Starting at image ${state.viewed}`);
while (Date.now() < end) {
  const seed = seedAt(state.viewed);
  if (await looksStructured(new Uint8Array(pixelWords(seed).buffer))) {
    state.liked++;
    state.likes.push(seed + "\\image.bmp");
    console.log(`Kept ${state.viewed}: ${seed}\\image.bmp`);
  }
  state.viewed++;
  if (state.viewed % MILESTONE === 0) {
    state.milestones.push([state.viewed, state.liked]);
    state = publish(state);
    console.log(`Milestone ${state.viewed}`);
  }
}
state = publish(state);
console.log(`Checked ${state.viewed - since} images, now at ${state.viewed}`);
