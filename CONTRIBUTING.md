# Contributing

This repository holds the model of the STeaMi board for CODAL. Drivers go to
[codal-stm32](https://github.com/letssteam/codal-stm32), samples to
[codal-steami-samples](https://github.com/steamicc/codal-steami-samples).

## Getting started

Work in the development environment, [codal-steami](https://github.com/steamicc/codal-steami):
`make setup` clones this repository in `codal/libraries/codal-stm32-STEAM32_WB55RG`. Then, in this
folder:

```bash
npm ci   # git hooks; needs Node.js 20.17 or later
```

The toolchain image has no Node.js: install the hooks and commit on your machine, not in the dev
container. Without the hooks, the same checks run on each pull request.

## Workflow

1. Open an issue.
2. Create a branch from `main`: `<type>/<kebab-case>`, for example `fix/edge-connector-pins`.
3. Build the default application and `COMPOSANTS_SAMPLE`; try them on a board when the change can alter
   how a program runs.
4. Open a pull request that references the issue (`Closes #N`).
5. It is merged with a squash once the CI is green: its title becomes the commit message.

Branch types: `feat`, `fix`, `docs`, `tooling`, `ci`, `test`, `style`, `chore`, `refactor`.

`main` is used as it is by the samples and by MakeCode: a merge reaches them at once.

## Commit messages

[Conventional Commits](https://www.conventionalcommits.org), in English, as in the STeaMi
libraries:

```text
<type>(<scope>): <Description with a capital letter and a final period.>
```

- Header of 78 characters at most; no emoji; no attribution line.
- Scope, optional: `model`, `cmake`, `target`, `scripts`, `ci`, `docs`, `deps`.

Examples:

```text
fix(model): Map P19 to PC0 and P20 to PC1.
docs: List the drivers of each board revision.
```

## Model

- A pin or a bus comes from the schematic of the board
  ([steami-reference-design](https://github.com/steamicc/steami-reference-design)), checked for
  each revision.
- Renaming a member breaks the samples: open the matching pull request in
  `codal-steami-samples` and merge both together.
- `I2C_TIMING_SM`, `I2C_TIMING_FM` and `I2C_TIMING_FMP` in `target.json` are the timings of the I2C at
  100 kHz, 400 kHz and 1 MHz, for its 64 MHz clock (PCLK1). They save the search of the Arduino core at
  the first transfer, about 0.1 s for each speed. If that clock changes, remove them, read the `TIMINGR`
  register at each speed after `i2c_init()`, and write the new values.
- The sources follow `.clang-format`; the CI checks it.

## Snapshots

`target-locked.json` pins the libraries at versions that work together. MakeCode and the samples do
not read it: they follow `main`. To renew it, once the libraries are tried on a board:

1. In a branch, run `python3 scripts/snapshot.py v1.2.0`, with the next version.
2. Open a pull request titled `chore(deps): Snapshot v1.2.0 of the libraries.`
3. Once it is merged, put the tag `v1.2.0` on the merged commit and push it.

In `codal-steami`, `make tag_codal-stm32-STEAM32_WB55RG VERSION=v1.2.0` does step 1: it creates the
branch and runs the script. It does not commit or push.

## Checks

| Check | What |
| --- | --- |
| `lint` | workflows, `clang-format` on `model/` and `samples/` |
| `build` | default application, `COMPOSANTS_SAMPLE` and `BLE_ANNONCE_SAMPLE` |
| `build (locked libraries)` | the default application with the locked libraries |
| `ci-ok` | green when the jobs above are |
| `check-commits` | branch name, commit messages |
| `pr-title` | pull request title |

The toolchain image is pinned by digest and follows the one of `codal-steami`.
