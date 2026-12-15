#!/usr/bin/env python3
"""Package source and textual evidence, never private payloads or build products."""
import argparse, hashlib, json, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
ALLOWED={'.c','.h','.cpp','.hpp','.py','.sh','.md','.json','.txt','.tsv','.log','.gd','.godot','.tscn','.template'}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('out',type=Path);a=p.parse_args()
 if a.out.exists():raise SystemExit('Refusing overwrite')
 files={}
 for f in ROOT.rglob('*'):
  if f.is_symlink() or not f.is_file():continue
  r=f.relative_to(ROOT);parts=r.parts
  if any(x in ('build','__pycache__','.pytest_cache','.git') for x in parts) or parts[:2]==('fixtures','r04') or r.name=='SHA256_MANIFEST.json':continue
  if f.suffix not in ALLOWED and f.name not in ('Makefile','.gitignore'):continue
  b=f.read_bytes();b.decode('utf-8');files[r.as_posix()]=b
 manifest={k:hashlib.sha256(v).hexdigest() for k,v in sorted(files.items())}
 files['SHA256_MANIFEST.json']=(json.dumps(manifest,indent=2)+'\n').encode()
 with zipfile.ZipFile(a.out,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for k,v in sorted(files.items()):z.writestr('Magitek-Studio-MGAS-INT-01/'+k,v)
 with zipfile.ZipFile(a.out) as z:
  assert z.testzip() is None and len(z.namelist())==len(files)
  for k,v in manifest.items():assert hashlib.sha256(z.read('Magitek-Studio-MGAS-INT-01/'+k)).hexdigest()==v
 print(json.dumps({'files':len(files),'bytes':a.out.stat().st_size,'sha256':hashlib.sha256(a.out.read_bytes()).hexdigest()},indent=2))
if __name__=='__main__':main()
