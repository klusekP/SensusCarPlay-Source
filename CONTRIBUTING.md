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

Never put in here what comes out of a car: reports, memory images, photos, Volvo's programs and libraries.
