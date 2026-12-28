# Working on SensusCarPlay

Nothing goes straight to `main`. Make a branch (or a fork), open a pull request, and @klusekP decides about it.

GitHub Actions runs two checks on each pull request, and both have to pass:

* **Tests**: `tests/run.sh`, the logic against a pretended radio and a pretended phone.
* **Build**: `build.py`, the package for the radio. It is kept with the run for 14 days.

The same on your own Mac or Linux computer, with `clang` and `ffmpeg` installed (on Linux with `ASAN_OPTIONS=detect_leaks=0`):

```sh
python3 -m venv .venv-dev && .venv-dev/bin/pip install -r tests/requirements.txt
PYTHON=$PWD/.venv-dev/bin/python bash tests/run.sh
.venv-dev/bin/python build.py
```

They say nothing about the car. Please write in the pull request what was tried in one, with its model and IHU version, and what was not.

## Releases

`README.homebrew.md` is the page of the app in [klusekP/SensusCarPlay](https://github.com/klusekP/SensusCarPlay), from where Homebrew installs it. For a new version:

1. Raise `Version` and `VersionName` in `app.conf`, and the name in `src/receiver.cpp`, `src/bluetooth.cpp` and `qml/main.qml`.
2. Write a section `## <version> • <title>` in `README.homebrew.md`, in English. `python3 tools/release.py check` looks at both; so does the check **Build**.
3. Merge. When the tests have passed on `main`, the workflow [release.yml](.github/workflows/release.yml) opens a pull request there with the package that was tested.
4. Merge that one. Homebrew finds the version a few minutes later, and a GitHub release is made.

A merge that leaves the version as it is releases nothing.

The workflow needs the secret `HOMEBREW_TOKEN`: a fine-grained personal access token for the repository `SensusCarPlay` only, with **Contents** and **Pull requests** set to read and write.

Never put in here what comes out of a car: reports, memory images, photos, Volvo's programs and libraries.
