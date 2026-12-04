"""Reconstruct pinned local dependencies from the official RC4 updater ZIP; no network or device access."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, io, json, shutil, tempfile, zipfile
ROOT=Path(__file__).resolve().parent
ARCHIVE_SHA256='0febe134d513bb06a92d977dbacf31912c5722bfb50ab89dbf31fc5886865f55'
PROBE_SHA256='42cf8984e278af03e203e4eaf791b8f9e694fc69738732193479c493c45e2aa5'
def digest(data): return hashlib.sha256(data).hexdigest()
def checked_zip(data):
    z=zipfile.ZipFile(io.BytesIO(data));names=z.namelist()
    if len(names)!=len(set(names)) or sum(i.file_size for i in z.infolist())>100*1024*1024:raise ValueError('Archive bounds')
    for i in z.infolist():
        n=PurePosixPath(i.filename)
        if n.is_absolute() or '..' in n.parts or ':' in i.filename or chr(92) in i.filename or (i.external_attr>>16)&0o170000==0o120000:raise ValueError('Archive path')
    if z.testzip() is not None:raise ValueError('Archive CRC')
    return z
def prepare(archive,probe):
    if archive.stat().st_size>64*1024*1024:raise ValueError('Input size')
    data=archive.read_bytes()
    if digest(data)!=ARCHIVE_SHA256:
        outer=checked_zip(data)
        name='BitNeryvo-Firmware-Update/sources/BitNeryvo-Native-Relink-Windows-x64.zip'
        data=outer.read(name)
    if digest(data)!=ARCHIVE_SHA256:raise ValueError('Native archive differs from reviewed RC4 release')
    asset=probe.read_bytes()
    if digest(asset)!=PROBE_SHA256:raise ValueError('Rebuilt SRAM probe differs')
    expected=json.loads((ROOT/'native-overlay/MANIFEST.json').read_bytes())
    destination=ROOT/'native-kit'
    if destination.exists():raise ValueError('native-kit must be absent; no overwrite')
    with tempfile.TemporaryDirectory(prefix='first-install-materials-') as tmp:
        work=Path(tmp);z=checked_zip(data)
        for name in expected['files_sha256']:
            if name in ('relink/README.md',):continue
            target=work/name;target.parent.mkdir(parents=True,exist_ok=True)
            target.write_bytes(z.read('BitNeryvo-Native-Relink/'+name))
        sdk=work/'relink/source/pico-sdk-2.3.1-source.zip';original=checked_zip(sdk.read_bytes());out=io.BytesIO();removed=[]
        with zipfile.ZipFile(out,'w',zipfile.ZIP_STORED) as transformed:
            for i in original.infolist():
                if i.filename=='tools/example_keys/private.pem':removed.append(i.filename)
                else:
                    payload=original.read(i.filename)
                    i.compress_type=zipfile.ZIP_STORED
                    transformed.writestr(i,payload)
        if removed!=['tools/example_keys/private.pem']:raise ValueError('Unexpected SDK source')
        sdk.write_bytes(out.getvalue())
        for name in ('MANIFEST.json','relink/README.md'):
            target=work/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes((ROOT/'native-overlay'/name).read_bytes())
        for name,pin in expected['files_sha256'].items():
            if digest((work/name).read_bytes())!=pin:raise ValueError('Material mismatch: '+name)
        shutil.copytree(work,destination)
    target=ROOT/'helpers/windows/first_install_probe/assets/identity_probe.uf2'
    target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(asset)
    print('Pinned reader/relink materials and SRAM probe prepared; no device accessed.')
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--rc4-updater-zip',required=True,type=Path);parser.add_argument('--rebuilt-probe',required=True,type=Path);args=parser.parse_args();prepare(args.rc4_updater_zip,args.rebuilt_probe)
