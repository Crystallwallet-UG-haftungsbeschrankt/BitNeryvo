# Contributing to BitNeryvo

Open a pull request from your branch. Describe the change, how you tested it, and any known limits. If you include third-party material, identify its source and retain its licence and notices. See our [licence guide](docs/LICENSING.md) and [third-party notices](THIRD_PARTY_NOTICES.md).

The signed-image tests require `cryptography==50.0.0` in the test Python environment. On Linux x86_64 with CPython 3.14.10, install the pinned wheels before running the checks:

```sh
python3.14 -m pip install --only-binary=:all: --require-hashes -r tools/requirements-verification.txt
```

On Windows x64 with CPython 3.14.10, use `python -m pip install --only-binary=:all: --require-hashes -r helpers/windows/requirements-update-runtime.txt`. On other Python environments, install the same `cryptography` version with its dependencies. Run the repository checks from the project root:

```sh
python tools/check_repository.py --history
python -m unittest discover -s tests -p "test_*.py"
```

For changes to cryptography, storage, unlocking, updates or signing, describe the affected security boundary and the tests that cover it. Send vulnerability reports through our [private reporting channel](SECURITY.md).

## Optional sign-off

Use `git commit -s` if you can make the declaration in the [Developer Certificate of Origin 1.1](DCO.txt) for your contribution. Your name and email address then appear in the public commit. Sign only for yourself.
