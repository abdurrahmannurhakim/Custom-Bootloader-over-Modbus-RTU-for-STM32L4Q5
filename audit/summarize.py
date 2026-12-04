from pathlib import Path
import difflib, hashlib, json, re
root=Path(__file__).resolve().parent.parent
audit=root/'audit'
manifest=[]
patch=[]
for old in sorted((audit/'original').rglob('*')):
    if not old.is_file(): continue
    rel=old.relative_to(audit/'original')
    new=root/rel
    manifest.append({'path':rel.as_posix(),'original_sha256':hashlib.sha256(old.read_bytes()).hexdigest(),'current_sha256':hashlib.sha256(new.read_bytes()).hexdigest()})
    patch.extend(difflib.unified_diff(old.read_text().splitlines(True),new.read_text().splitlines(True),fromfile='original/'+rel.as_posix(),tofile='patched/'+rel.as_posix()))
(audit/'changes.patch').write_text(''.join(patch))
(audit/'manifest.json').write_text(json.dumps(manifest,indent=2))
for variant in ['Original-O0','Patched-O0','Patched-O2']:
    path=audit/('build-'+variant)/'disassembly.txt'
    if not path.exists():continue
    text=path.read_text()
    name='BranchToFirmware' if variant.startswith('Patched') else 'JumpToFirmware'
    match=re.search(r'^[0-9a-f]+ <'+name+r'>:\n.*?(?=\n\n)',text,re.M|re.S)
    if match:
        (audit/('handoff-'+variant+'.txt')).write_text(match.group(0)+'\n')
        if variant.startswith('Patched'):
            after=match.group(0).split('MSP, r0')[1].split('bx\tr1')[0]
            assert not re.search(r'\b(push|pop|ldr|str|ldm|stm|bl)\b',after)
            assert 'cpsie' in after
print('Saved source backup hashes, review patch, and verified handoff assembly (O0/O2).')
