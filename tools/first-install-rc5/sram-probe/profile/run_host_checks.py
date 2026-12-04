"""MSVC AddressSanitizer profile regression; no hardware access."""
from pathlib import Path
import os, shutil, subprocess
HERE=Path(__file__).resolve().parent
OUT=HERE/'build'
def run(args,**kw):
    p=subprocess.run(args,capture_output=True,text=True,**kw)
    if p.returncode:raise RuntimeError(p.stdout+p.stderr)
    return p
if __name__=='__main__':
    OUT.mkdir(exist_ok=True)
    vs=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/Installer/vswhere.exe'
    install=run([str(vs),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath']).stdout.strip()
    vc=Path(install)/'VC/Auxiliary/Build/vcvars64.bat';env=os.environ.copy()
    for line in run(f'cmd.exe /d /s /c ""{vc}" >nul && set"').stdout.splitlines():
        if '=' in line and not line.startswith('='):k,v=line.split('=',1);env[k]=v
    cl=shutil.which('cl.exe',path=env.get('Path',env.get('PATH')))
    source=[HERE/'bn_flash_profile.c',HERE/'bn_sfdp_rp2350.c',HERE/'tests/test_profile.c']
    exe=OUT/'test_profile.exe'
    run([cl,'/nologo','/std:c11','/O2','/W4','/WX','/fsanitize=address','/Zi','/TC','/I'+str(HERE/'tests/stubs'),*map(str,source),'/Fe:'+str(exe)],cwd=OUT,env=env)
    print(run([str(exe)],cwd=OUT,env=env).stdout.strip())
