"""Compile only the host simulation core. Never communicates with a console."""
from pathlib import Path
import os, shlex, subprocess, sys, argparse

root=Path(__file__).resolve().parents[1]
out=root/'build';out.mkdir(exist_ok=True)
name='shadowkraken-core.dll' if sys.platform=='win32' else 'libshadowkraken-core.dylib' if sys.platform=='darwin' else 'libshadowkraken-core.so'
parser=argparse.ArgumentParser()
parser.add_argument('--compiler',default=os.environ.get('CC','gcc' if sys.platform=='win32' else 'cc'))
compiler=shlex.split(parser.parse_args().compiler)
subprocess.run([sys.executable,str(root/'tools/generate_locales.py')],check=True)
if Path(compiler[0]).name.lower() in ('cl','cl.exe'):
    args=['/nologo','/LD','/O2','/W4','/WX','/wd4505','/D_CRT_SECURE_NO_WARNINGS','/Isrc','/Ibuild','/std:c11','src/core.c','src/closeflow.c','src/manager_status.c','src/game_name.c','src/i18n.c','/Fo'+str(out)+os.sep,'/Fe'+str(out/name),'/link']
    args+=['/EXPORT:'+s for s in ['sk_init','sk_request','sk_can_keep','sk_request_keep','sk_tick','sk_busy','sk_name','sk_process_kind','sk_close_authorized','sk_close_begin','sk_close_tick','sk_kraken_status','sk_shadow_endpoint','sk_game_name_json','sk_game_name_lookup','sk_set_console_language','sk_console_language','sk_locale_tag','sk_title_tag','sk_title_fallback_tag','sk_text']]
    subprocess.run(compiler+args,cwd=root,check=True)
    print('Host simulation core built:',name)
    sys.exit(0)
flags=['-dynamiclib'] if sys.platform=='darwin' else ['-shared']
if sys.platform!='win32':flags+=['-fPIC']
subprocess.run(compiler+flags+['-O2','-Wall','-Wextra','-Werror','-Wno-unused-function','-Isrc','-Ibuild','src/core.c','src/closeflow.c','src/manager_status.c','src/game_name.c','src/i18n.c','-o',str(out/name)],cwd=root,check=True)
print('Host simulation core built:',name)
