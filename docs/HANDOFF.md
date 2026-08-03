# Handoff: pushing this to real GitHub repositories

Six repositories total: this one (Arch) plus five submodules (ArchJS, ArchNet, ArchSearch, ArchHTML, ArchRender). Each already has real, working git history: built, compiled, and tested standalone before being wired together, then verified again as a whole. You're pushing what already works, not setting anything up from scratch.

No remotes are pre-configured (deliberately: GitHub Desktop's one-click "Publish repository" only appears on a repo with no remote yet, so nothing gets in its way).

## Using GitHub Desktop

For each of the six folders:

1. **File > Add Local Repository**, point it at the folder.
2. Click **Publish repository**. Uncheck "Keep this code private" if you want it public, pick the account/org, and it creates the GitHub repo and pushes in one step.

That's the whole workflow for five of the six. The order you do them in matters, though:

## Push order (this is the part that avoids CI failures)

Every repo's CI checks out its submodules recursively. If a repo's CI runs before whatever it depends on exists on GitHub yet, that checkout step fails, not because anything is wrong with the code, just bad timing.

1. **ArchNet** first. Nothing depends on anything, so this is always safe.
2. **ArchJS**, **ArchHTML**, **ArchRender**, in any order. None of these three depend on anything either.
3. **ArchSearch**. Its CI pulls in a nested copy of ArchNet (`deps/archnet`), so publish this only after ArchNet already exists on GitHub.
4. **Arch** last. Its CI pulls in all five of the above as submodules, so publish this only after all five already exist.

If you publish out of order anyway: nothing is broken permanently. The affected CI run just fails once; re-run it from the repository's Actions tab once the dependency exists, or push any small follow-up commit to retrigger it.

## One step that needs a terminal, not just GitHub Desktop

Each submodule's URL (in `.gitmodules`, both here and nested inside ArchSearch) is currently a placeholder: `https://github.com/WebArchOSS/<Name>.git`. If you publish under that exact org, everything already lines up and you can skip this section entirely. If you publish under your own username or a different org instead, the submodule references need to point there too:

```
cd Arch
# edit .gitmodules: change each of the five URLs to your actual account
git submodule sync --recursive
git add .gitmodules
git commit -m "Point submodules at their real URLs"
git push
```

Same idea for ArchSearch's nested reference to ArchNet, if that one also needs correcting:
```
cd ArchSearch
git submodule set-url deps/archnet https://github.com/<you>/ArchNet.git
git add .gitmodules
git commit -m "Point deps/archnet at the real ArchNet URL"
git push
```

GitHub Desktop doesn't have a button for `git submodule sync`, which is the one command above that actually matters (editing `.gitmodules` itself is just editing a text file, which Desktop handles fine as a normal commit). A terminal, used just for that one command, is the simplest way through this specific step.

## Verify it actually works end to end

Once everything's pushed, clone Arch fresh somewhere else, the way a new contributor would:
```
git clone --recurse-submodules https://github.com/<you>/Arch.git Arch-verify
cd Arch-verify
python3 tools/run_tests.py
```
If `engine/js`, `engine/network`, `engine/search`, `engine/parser`, and `engine/renderer` all have real files in them (not empty directories) and the test suite runs, everything resolved correctly.

## Why not just hand you something that already works end to end

Because none of this could be verified without a real GitHub repository existing somewhere, and this sandbox has no network access to create one. Everything up through "does the combined tree actually compile and pass all 188 tests" was verified locally, repeatedly, using local filesystem paths standing in for what will become real GitHub URLs. The only thing left untested is the GitHub-specific mechanics themselves, which is exactly what the verification step above checks.
