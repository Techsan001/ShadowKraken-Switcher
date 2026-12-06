"""Create reviewed versioned artifacts locally. Never uploads or changes GitHub."""
import argparse,hashlib,io,json,re,subprocess,zipfile,stat
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def git(*args):return subprocess.check_output(['git',*args],cwd=R)
def sha(data):return hashlib.sha256(data).hexdigest()
def archive(path,items):
    with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,data in sorted(items.items()):
            info=zipfile.ZipInfo(name,(2026,12,6,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
            info.external_attr=(0o100644<<16);z.writestr(info,data)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        assert all(not n.startswith('/') and '..' not in Path(n).parts for n in z.namelist())
def main():
    p=argparse.ArgumentParser();p.add_argument('--sdk-source',type=Path,required=True);a=p.parse_args()
    if git('status','--porcelain').strip():raise SystemExit('Commit and review the source first; working tree must be clean')
    version=re.search(r'SK_VERSION "([0-9.]+)"',(R/'src/version.h').read_text(encoding='utf-8')).group(1)
    commit=git('rev-parse','HEAD').decode().strip();tag='v'+version
    output=R/'dist'/('release-'+tag)
    if output.exists():assert not any(output.iterdir()),'Release staging already contains files; refusing overwrite'
    output.mkdir(exist_ok=True)
    elf=(R/'dist/shadowkraken.elf').read_bytes();assert elf[:4]==b'\x7fELF'
    expected=re.search(r'SHA-256: `([a-f0-9]{64})`',(R/'docs/VALIDATION.md').read_text(encoding='utf-8')).group(1)
    assert sha(elf)==expected,'Built ELF differs from the documented tested artifact'
    sdk=a.sdk_source.resolve();assert (sdk/'LICENSE').is_file() and (sdk/'Makefile').is_file() and (sdk/'crt').is_dir()
    sdk_items={}
    for path in sorted(sdk.rglob('*')):
        relative=path.relative_to(sdk)
        if '.git' in relative.parts or '__pycache__' in relative.parts:continue
        if path.is_symlink():raise ValueError('SDK source links require manual review: '+str(relative))
        if not path.is_file():continue
        assert path.suffix.lower() not in ('.elf','.dll','.exe','.so','.a','.o','.pyc','.zip'), 'Unexpected SDK binary'
        sdk_items['ps5-payload-sdk-v0.43/'+relative.as_posix()]=path.read_bytes()
    sdk_name='ps5-payload-sdk-v0.43-source.zip';archive(output/sdk_name,sdk_items)
    elf_name='ShadowKraken-Switcher-'+tag+'.elf';(output/elf_name).write_bytes(elf)
    source_name='ShadowKraken-Switcher-'+tag+'-source.zip'
    (output/source_name).write_bytes(git('archive','--format=zip','--prefix=ShadowKraken-Switcher-'+tag+'/',commit))
    manifest=dict(project='ShadowKraken Switcher',version=version,first_basic_public_release=version=='0.1.5',experimental=True,source_commit=commit,source_tag=tag,elf_bytes=len(elf),elf_sha256=sha(elf),sdk='ps5-payload-dev/sdk v0.43',sdk_source_asset=sdk_name,validation='docs/VALIDATION.md',history='docs/HISTORY.md')
    manifest_bytes=(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n').encode()
    (output/'release-manifest.json').write_bytes(manifest_bytes)
    items={'shadowkraken.elf':elf,'release-manifest.json':manifest_bytes,'SHA256SUMS.txt':(sha(elf)+'  shadowkraken.elf\n').encode()}
    for name in ('LICENSE','CREDITS.md','README.md','CHANGELOG.md','docs/INSTALL.md','docs/README.fr.md','docs/VALIDATION.md','docs/HISTORY.md','docs/SDK-SOURCE.md','docs/UPSTREAM.md','docs/LOCALIZATION.md'):
        items[name]=(R/name).read_bytes()
    for path in (R/'LICENSES').glob('*'):
        if path.is_file():items['LICENSES/'+path.name]=path.read_bytes()
    zip_name='ShadowKraken-Switcher-'+tag+'.zip';archive(output/zip_name,items)
    files=[output/elf_name,output/zip_name,output/source_name,output/sdk_name,output/'release-manifest.json']
    (output/'SHA256SUMS.txt').write_text(''.join(sha(f.read_bytes())+'  '+f.name+'\n' for f in files),encoding='ascii')
    with zipfile.ZipFile(output/zip_name) as z:assert z.read('shadowkraken.elf')==elf
    print(json.dumps(dict(output=str(output),manifest=manifest,assets=[f.name for f in files]+['SHA256SUMS.txt']),indent=2))
if __name__=='__main__':main()
