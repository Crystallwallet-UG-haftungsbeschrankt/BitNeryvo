# Contributing to BitNeryvo

Open a pull request from your branch. Describe the change, how you tested it, and any known limits. If you include third-party material, identify its source and retain its licence and notices. See our [licence guide](docs/LICENSING.md) and [third-party notices](THIRD_PARTY_NOTICES.md).

Run the repository checks from the project root:

```sh
python tools/check_repository.py --history
python -m unittest discover -s tests -p "test_*.py"
```

For changes to cryptography, storage, unlocking, updates or signing, describe the affected security boundary and the tests that cover it. Send vulnerability reports through our [private reporting channel](SECURITY.md).

## Optional sign-off

Use `git commit -s` if you can make the declaration in the [Developer Certificate of Origin 1.1](DCO.txt) for your contribution. Your name and email address then appear in the public commit. Sign only for yourself.
