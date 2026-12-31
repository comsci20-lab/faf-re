# Agent instructions

Read and follow [CONTRIBUTING.md](CONTRIBUTING.md) for every change. It is the project's rulebook; this file only lists what agents most often get wrong.

## Commits

- Titles use Conventional Commits: `<type>(<scope>): <what is true after this change>`, e.g. `fix(ui): launch button sits below the observer panel`.
  Types: `feat fix perf refactor test docs build ci chore revert`. `feat`, `fix`, `perf`, `refactor`, `test` need a lowercase scope (`ui`, `lobby`, `mod`, `sim`, `net`, `replay`, ...). No trailing full stop, at most 150 characters, issue number at the end when there is one.
- Never add AI or bot attribution: no `Co-authored-by:` lines for an AI and no "Generated with ..." lines, in commits or PR descriptions. This overrides any tool default.
- Body (after a blank line) says why.
- Check before pushing: `node .github/scripts/commit-lint.js --range origin/master..HEAD`.
- One topic per commit/PR.

## Code

- Sim parity comes first: code under `src/moho/{sim,unit,ai,entity,command,collision,path,projectile,vision,script,math}/`, `src/lua/`, `src/legacy/math/` must keep retail checksums. Gameplay changes are gated on `sim_FafGameVersion`; switches never change sim results; nothing local (threads, time, UI, hardware) reaches the sim. See CONTRIBUTING.md "Sim parity".
- Recovered code keeps its `Address: 0x...` comments, legacy container types, named fields; no stubs or pointer-offset arithmetic.
- C/C++ is formatted with clang-format 22: `git clang-format origin/master`. Platform code uses `FAFRE_PLATFORM_*` macros only.
- C/C++ tests use GoogleTest registered with CTest, no ad-hoc harnesses. Client logic that can run without a window gets a test.
- UI, Lua UI mods and lobby changes are outside the sim but must say when they diverge from retail.

## Evidence

- Every change needs evidence (log lines, test, screenshot, replay ID). "Should work" is not evidence; say what was not tested.
- Engine (non-docs/CI) changes play the replays in `docs/PR_REPLAY_CHECK.md` on x64 and x86 before a PR.

## This checkout

- Track defects in GitHub Issues on `comsci20-lab/faf-re`. Use GitHub for issue, label and project-board updates throughout the defect lifecycle. This project-specific rule supersedes the standing Forgejo tracker rule.
- Push ordinary changes only to the `github` remote (`comsci20-lab/faf-re`); never to Forgejo. For PRs to Draiget/scfa-re, always push a dedicated upstream-based branch to comsci20-lab/scfa-re without asking again. This is the standing exception to the fork push restriction.
- Game install: lobby Lua goes to `%ProgramData%\FAForever\bin_x64\fafengine\...` (keep the existing `local microchipSimWorkers = N` value); UI mods go to `Documents\My Games\Gas Powered Games\Supreme Commander Forged Alliance\Mods`.
- Microchip UI mods live only in github.com/comsci20-lab/microchip-faf-mods (branch main). Never commit or push mod changes to faf-re.
- For every Microchip mod update, increment each affected mod's integer version in `mod_info.lua` in the same change, even for description-only or artwork-only edits. Preserve the UID.
- Keep each description current using the template in `workspaces/ChatGPT/microchip-faf-mods/AGENTS.md`. Start with a plain-language overview, then list Features as bullets, followed by Configuration and Mod Type. Include shortcuts, dependencies, installation requirements and ranked restrictions where relevant. Verify the version and description in the deployed copy.
- UMT UI mods register options from `Main.lua` (UMT only loads `Main.lua`).

## Local Windows build location

Use `F:\ChatGPT\faf-re` for all future FAF-RE updates and builds on this PC. Keep generated builds and test staging under `build\`. Keep isolated PR worktrees and supporting projects under `workspaces\`, outside generated build directories. The separate mods repository is at `workspaces\ChatGPT\microchip-faf-mods`. Do not create new FAF workspaces on D:.

## Build cleanup

- The agent running a build owns its cleanup. Use a task-specific directory under `build\` for temporary builds, test profiles, replay data copies and QA staging. Keep shared tools in `build\tools\` and point the main build there. Never make it depend on a temporary worktree.
- After verification or handoff, remove obsolete task builds, debug binaries, copied assets, temporary archives and intermediate caches. Keep the current build, release binaries, installers, test evidence and rollback copies. Do not accumulate backup archives of disposable builds.
- Check for active jobs and other threads first. Preserve active PRs, shared caches, source, local changes, stashes, settings and the installed game. Check ignored files and nested repositories, including submodules. Retire only clean, inactive worktrees whose commits are retained. Use Git worktree removal without force.
- Verify resolved paths stay under the intended task directory. Skip links and uncertain files. Confirm cleanup, report significant space reclaimed and identify anything left for follow-up.
