// Local manual build & deploy script for GitHub Pages (gh-pages branch).
// Usage:
//   npm run deploy:gh-pages          (from site/)
//   npm run deploy:site              (from repo root)
//   DRY=1 npm run deploy:gh-pages    (build & stage only, skip git push)

import { execFileSync } from "node:child_process";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";

const siteDir = path.resolve(import.meta.dirname, "..");
const repoDir = path.resolve(siteDir, "..");
const distDir = path.join(siteDir, "dist");

function git(args, cwd = repoDir) {
  return execFileSync("git", args, { cwd, encoding: "utf8" }).trim();
}

function run(cmd, args, cwd) {
  execFileSync(cmd, args, { cwd, stdio: "inherit", shell: true });
}

console.log("[deploy:gh-pages] 1/3 Building site locally...");
run("npm", ["run", "build"], siteDir);

if (!fs.existsSync(path.join(distDir, "index.html"))) {
  throw new Error("Build output missing dist/index.html");
}

const remoteUrl = git(["remote", "get-url", "origin"], repoDir);
const rev = git(["rev-parse", "--short", "HEAD"], repoDir);
const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), "emberfall-gh-pages-"));

try {
  console.log("[deploy:gh-pages] 2/3 Preparing clean gh-pages bundle...");
  fs.cpSync(distDir, tmpDir, { recursive: true });
  fs.writeFileSync(path.join(tmpDir, ".nojekyll"), "");
  fs.copyFileSync(
    path.join(tmpDir, "index.html"),
    path.join(tmpDir, "404.html")
  );

  // Measure bundle size for transparency
  let totalBytes = 0;
  let fileCount = 0;
  const walk = (dir) => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) walk(full);
      else {
        fileCount++;
        totalBytes += fs.statSync(full).size;
      }
    }
  };
  walk(tmpDir);
  console.log(
    `[deploy:gh-pages] Staged ${fileCount} files (${(totalBytes / 1024 / 1024).toFixed(2)} MB)`
  );

  if (process.env.DRY) {
    console.log(`[deploy:gh-pages] DRY=1 set; skipping push. Staging dir: ${tmpDir}`);
    process.exit(0);
  }

  console.log(`[deploy:gh-pages] 3/3 Pushing to ${remoteUrl} (branch: gh-pages)...`);
  git(["init", "-b", "gh-pages"], tmpDir);
  git(["config", "user.name", git(["config", "user.name"], repoDir) || "Emberfall Deploy"], tmpDir);
  git(["config", "user.email", git(["config", "user.email"], repoDir) || "deploy@emberfall.local"], tmpDir);
  git(["add", "-A"], tmpDir);
  git(["commit", "-m", `Deploy Emberfall Abbey promo site (${rev})`], tmpDir);
  git(["remote", "add", "origin", remoteUrl], tmpDir);
  execFileSync("git", ["push", "--force", "origin", "gh-pages:gh-pages"], {
    cwd: tmpDir,
    stdio: "inherit",
  });

  console.log("\n[deploy:gh-pages] Done!");
  console.log("URL: https://ring-experimental.github.io/emberfall-abbey/");
} finally {
  if (!process.env.DRY) {
    fs.rmSync(tmpDir, { recursive: true, force: true });
  }
}
