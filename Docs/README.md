# CIV5: Clean-Room Civilization V Reimplementation

This project is a clean-room reimplementation of the game rules and presentation
of Sid Meier's Civilization V, built on Unreal Engine 5.8. It is not affiliated
with or endorsed by the rights holders.

## Clean-room policy

1. **No original code or assets in this repository.** The original game's
   executables, libraries, scripts, textures, models, sounds, maps, localization
   files, and save formats must never be committed here, in any branch, in any
   history, or in any attachment.
2. **Rules come from specs, not from copies.** Every rule implemented here is
   written first as a spec in `Docs/specs/`, derived from one of two sources:
   - **Observed behavior**: what a person sees or measures when playing a copy
     the contributor owns (outcomes, numbers, timings, UI flows).
   - **Data the user owns**: files the user has legally obtained and is
     permitted to analyze for interoperability, such as their own save files
     or configuration they have the right to read.
3. **Implementation follows the spec.** Code is written from the spec only. A
   contributor who has studied original internals for a given subsystem should
   not write that subsystem's code. Keep the spec as the sole interface between
   analysis and implementation.
4. **Reverse-engineering output stays local.** Decompiler output, disassembly,
   extracted assets, memory dumps, and traces are working material. Keep them in
   local folders that are git-ignored (`Reference/`, `ReferenceDumps/`) and never
   reference their contents verbatim in committed files. Specs paraphrase
   observations in our own words.
5. **Assets are original.** Art, audio, and text shipped with this project are
   created for it or come from sources with a license that allows redistribution.
   Recorded provenance goes in `Docs/assets/`.
6. **Names and identifiers.** Do not copy original identifiers, string tables, or
   file layouts into code or content. Use names chosen for this project.

## Review checklist for every change

- [ ] Does the change touch rules? Is there a spec under `Docs/specs/` that
      describes the behavior, and does it cite observation or user-owned data?
- [ ] Does any file include original-game bytes, strings, art, or dumps?
      (If yes, remove it before committing.)
- [ ] Is code derived from the spec rather than copied from analysis output?
- [ ] Does `CivSim` still compile without `Engine` or `UMG`?

## Repository layout

| Path | Purpose |
| --- | --- |
| `CIV5.uproject` | Unreal project entry point. |
| `Source/CivSim/` | Engine-independent game state and rules (plain C++). |
| `Source/CivView/` | Unreal rendering, input, and UI. Depends on `CivSim`. |
| `Content/` | Original project assets (created or licensed for this project). |
| `Config/` | Engine and project configuration. |
| `Docs/` | Policy, specs, and design notes. |
| `Reference/` | **Git-ignored.** Local reverse-engineering inputs. |

## Module dependency rule

```
CivView  --->  CivSim
  (Unreal)     (plain C++, no Engine, no UMG)
```

- `CivSim` may depend only on the C++ standard library. It must not include
  Engine or UMG headers and must not list them in its `Build.cs`.
- `CivView` may depend on `CivSim` and on Unreal modules.
- `CivSim` never depends on `CivView`.

## Specs

Specs live in `Docs/specs/`. Each file names the subsystem, the observed
behavior it describes, its evidence source (observation or user-owned data),
and the open questions. A rule without a spec is not implemented.
