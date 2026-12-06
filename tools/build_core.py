"""Compile only the host simulation core. Never communicates with a console."""
from pathlib import Path
import os, shlex, subprocess, sys, argparse

root=Path(__file__).resolve().parents[1]
out=root/'build';out.mkdir(exist_ok=True)
name='shadowkraken-core.dll' if sys.platform=='win32' else 'libshadowkraken-core.dylib' if sys.platform=='darwin' else 'libshadowkraken-core.so'
parser=argparse.ArgumentParser()
parser.add_argument('--compiler',default=os.environ.get('CC','gcc' if sys.platform=='win32' else 'cc'))
compiler=shlex.split(parser.parse_args().compiler)
if Path(compiler[0]).name.lower() in ('cl','cl.exe'):
    args=['/nologo','/LD','/O2','/W4','/WX','/Isrc','src/core.c','/Fo'+str(out/'core.obj'),'/Fe'+str(out/name),'/link']
    args+=['/EXPORT:'+s for s in ['sk_init','sk_request','sk_tick','sk_busy','sk_name','sk_process_kind']]
    subprocess.run(compiler+args,cwd=root,check=True)
    print('Host simulation core built:',name)
    sys.exit(0)
flags=['-dynamiclib'] if sys.platform=='darwin' else ['-shared']
if sys.platform!='win32':flags+=['-fPIC']
subprocess.run(compiler+flags+['-O2','-Wall','-Wextra','-Werror','-Isrc','src/core.c','-o',str(out/name)],cwd=root,check=True)
print('Host simulation core built:',name)
