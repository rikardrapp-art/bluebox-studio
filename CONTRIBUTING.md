# Contributing to bluebox:studio

Thanks for helping. The mod patches real hardware, so changes are tested on a
bluebox desktop before a release. Work happens on the `duck` branch: open pull
requests there. Fixes to Cobalt's own features are often better sent to
[Cobalt](https://github.com/sbsmnt/bluebox-cobalt-mod).

## Before opening a pull request

- Build with Arm GNU Toolchain **13.2.Rel1** (see
  [Building from source](#building-from-source)). Other compiler
  versions produce different payloads and a different output SHA256.
- Commit the regenerated `patch_bluebox.html`, `patch_bluebox.py`,
  `patch_manifest.json` and `docs/index.html` from `build.sh`.
- Run `python3 tests/run_checks.py /path/to/BLUEBOX.BIN` and say in the pull
  request which suites you ran.
- Put new code in its own flash gap and backup SRAM line, and say which
  addresses it uses.
- Say what you tested on hardware, and with which firmware.
- Never commit firmware images (`BLUEBOX.BIN`, patched or original).

## Licence of contributions

By sending a contribution you agree that it is licensed under the
[GPL-3.0](LICENSE), like the rest of the project.

## Building from source

Requirements: Arm GNU Toolchain **13.2.Rel1** (other GCC versions produce
different payloads), Python 3 and the original firmware.

```sh
ARM_CC=/path/to/arm-none-eabi-gcc ARM_OBJCOPY=/path/to/arm-none-eabi-objcopy \
ARM_NM=/path/to/arm-none-eabi-nm sh build.sh /path/to/BLUEBOX.BIN
```

`build.sh` compiles the payloads into `build/` and regenerates
`patch_bluebox.html`, `patch_bluebox.py`, `patch_manifest.json`, `themes/`
and `docs/index.html`.

### Tests

The tests run the real patched firmware routines in the Unicorn emulator,
compile host-side DSP checks with sanitizers, and drive both patchers.

```sh
python3 -m pip install -r tests/requirements.txt
python3 tests/run_checks.py /path/to/BLUEBOX.BIN
```

They need Node.js and a host C compiler; add `--browser` to also run the
Playwright end-to-end test. Regression tests compare against earlier
development builds kept in `tests/references/` (patch data only, no
firmware). The tests cover correctness, not sound or CPU load on the device.

### Continuous integration

`.github/workflows/pages.yml` runs on every push and pull request. It checks
that no firmware image is committed, that the Python sources compile, that
the theme presets load, and that `docs/index.html` matches
`patch_bluebox.html`. It also runs the patcher page tests and the sanitized
DSP host tests. The emulator suite needs the original firmware, so run
`tests/run_checks.py` locally before pushing.

The patcher page people use is on the Riko Mods website, in its own
repository. It is a copy of `patch_bluebox.html`.

## Layout

| Path | Contents |
|---|---|
| `src/` | Payload sources (M7 audio core, M4 UI core) and linker scripts |
| `tools/` | Release builder and patcher templates |
| `tests/` | Emulator, host and patcher tests |
| `themes/` | Theme presets as JSON |
| `docs/` | Second copy of the patcher page |
| `assets/readme/` | README and manual images, made by `node tools/readme_images.cjs` from the patcher page |
| `MANUAL.md`, `BRUKSANVISNING.md` | The user manual in English and Swedish |
| `.github/workflows/` | Checks and Pages deployment |
| `patch_bluebox.html`, `patch_bluebox.py` | Ready-to-use patchers |
