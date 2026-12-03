# Windows binary notices

Run `bundle.py DESTINATION` with the exact interpreter used for PyInstaller,
or import `bundle_notices(destination: Path) -> dict` with this directory on
the import path. The destination must not exist. Invoke before the final
package manifest and ZIP are written. Ship the complete output with each app.

The profile is intentionally restricted to CPython 3.14.10 x64, Tcl/Tk 9.0.4,
OpenSSL 3.5.9 and `dependencies.json`. Version changes need a corresponding
review of native libraries and notices. This collector does not infer a complete
software bill of materials from the finished executable. The build's imports
and native DLL inventory must still match this profile.

Full Python and Tcl/Tk texts come from the build runtime; installed package
texts come from package metadata. Additional texts are unchanged upstream
license files with their sources in `texts/SOURCES.json`. License files are
third-party material under their original terms. The collector code is part
of this repository under Apache-2.0.

Each app also includes our project LICENSE and NOTICE.
