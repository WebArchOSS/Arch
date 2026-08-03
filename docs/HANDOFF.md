# Handoff: pushing this to real GitHub repositories

Six repositories total: this one (Arch) plus five submodules (ArchJS, ArchNet, ArchSearch, ArchHTML, ArchRender). Right now every remote and every submodule URL points at placeholders under a `WebArchOSS` GitHub org. If that isn't your actual org or username, you'll need to adjust; every step below says exactly where.

Each of the six already has real, working git history (not just files): built, compiled, and tested standalone before being wired together, then verified again as a whole. You're pushing what already works, not setting anything up from scratch.

## 1. Create six empty repositories on GitHub

`Arch`, `ArchJS`, `ArchNet`, `ArchSearch`, `ArchHTML`, `ArchRender`. Create each **empty**: no README, no license, no `.gitignore` from GitHub's UI. Each repo you've been handed already has all of that; letting GitHub add its own would just create a conflicting initial commit.

## 2. Push the five components first, ArchNet before ArchSearch

Each is a complete, independent repository. From inside each unzipped folder:

```
cd ArchJS
git push -u origin main
```

If your GitHub org or username isn't `WebArchOSS`, do this first in each folder instead:
```
git remote set-url origin https://github.com/<you>/ArchJS.git
git push -u origin main
```

Repeat for `ArchNet`, `ArchHTML`, `ArchRender`, and `ArchSearch`, but push **ArchNet before ArchSearch**: ArchSearch's own nested submodule (`deps/archnet`) points at ArchNet's repository, and pushing order doesn't matter for git itself, but you'll want ArchNet to actually exist on GitHub before you try to verify ArchSearch's submodule resolves correctly in step 4.

**If your org/username differs from `WebArchOSS`**, ArchSearch also needs its nested submodule pointed at the right place:
```
cd ArchSearch
git submodule set-url deps/archnet https://github.com/<you>/ArchNet.git
git add .gitmodules
git commit -m "Point deps/archnet at the real ArchNet URL"
git push
```

## 3. Push Arch

```
cd Arch
git push -u origin main
```

**If your org/username differs from `WebArchOSS`**, update all five URLs in `.gitmodules` first, then:
```
git submodule sync --recursive
git add .gitmodules
git commit -m "Point submodules at their real URLs"
git remote set-url origin https://github.com/<you>/Arch.git
git push -u origin main
```

## 4. Verify it actually works end to end

Clone Arch fresh, somewhere else entirely, the way a new contributor would:
```
git clone --recurse-submodules https://github.com/<you>/Arch.git Arch-verify
cd Arch-verify
python3 tools/run_tests.py
```
If `engine/js`, `engine/network`, `engine/search`, `engine/parser`, and `engine/renderer` all have real files in them (not empty directories) and the test suite runs, every submodule resolved correctly. If any directory is empty, its submodule URL doesn't match where you actually pushed it; double check `.gitmodules` and re-run `git submodule sync --recursive` there.

## Why not just hand you one zip that already works

Because none of this could be verified without a real GitHub repository existing somewhere, and this sandbox has no network access to create one. Everything up through "does the combined tree actually compile and pass all 188 tests" was verified locally, repeatedly, using local filesystem paths standing in for what will become real GitHub URLs. The only thing left untested is the GitHub-specific mechanics themselves (auth, remote resolution, a truly fresh clone), which is exactly what step 4 above checks.
