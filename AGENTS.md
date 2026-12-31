# Genesis · Blood 0.0.28

## Smallest useful context

- Check the current revision and local changes. Start with one row below. Search for the symbol with `rg -n` or GitHub search, then read the matching function and its callers as needed. Reuse unchanged results.
- Keep patches focused. Inspect the source diff separately from generated files. Avoid printing Base64, binaries, full logs or generated `Genesis.html`. Use hashes, test summaries and the first actionable error with nearby lines.
- Check installed tools before provisioning. Reuse compatible builds and caches. Keep temporary tools outside the repo.

## Where to start

| Change | Entry points |
|---|---|
| Fireworks, shapes, timing | `fireworks.blood` — `launch`, `burst`, `year`, `gen_show` |
| Particle Life physics | `main.blood` — `gen_step`. Measure with `benchmark.py` |
| Skyline, trails, reflections | `night.h` — `init_night`, `paint_night`. Scaling and fade in `scale.h` |
| Controls and labels | `windows.c` and `web.html`. Match effect IDs, keys and README |
| Build or launch | `build.ps1`, `.github/workflows/windows.yml`, `Start-Genesis.bat` |

Keep particle dynamics in Blood. For Blood edits use `.agents/skills/blood/SKILL.md` and consult only relevant reference sections. If the buffer layout or exports change, check both hosts and `smoke.mjs`.

## Verify affected paths

- Docs only: check links, commands and diff. Skip application builds.
- Blood: run `blood check`, `blood test`, `blood lint`. Rebuild both targets for shared runtime changes.
- Browser: use the commands in README under Build. Blood produces `core.wasm`. `display.c` with `night.h` and `scale.h` produces `display.wasm`. Rebuild missing or stale modules, then run `python pack.py core.wasm display.wasm` and `node smoke.mjs`. Inspect changed visuals or controls in a browser.
- Windows: `./build.ps1` runs Blood checks, scaling tests and EXE smoke test. It copies the existing HTML. Refresh HTML first when affected.
- For a runnable update, refresh the tracked ZIP separately from CI. Verify its root contains matching `Genesis.exe`, `genesis_core.dll`, `Genesis.html` and `LICENSE`. Keep the BAT offline.
- Report changes, tests and unverified targets briefly in German. Distinguish cross-compilation from Windows execution.
