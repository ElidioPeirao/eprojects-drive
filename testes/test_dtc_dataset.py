"""Checks provenance, code quality, license retention and the reproducible input/output."""
from pathlib import Path
import csv,gzip,hashlib,json,re,struct,zlib
r=Path(__file__).resolve().parent.parent
b=r/'biblioteca';m=json.loads((b/'MANIFESTO.json').read_text(encoding='utf-8'))
rows=list(csv.DictReader((b/'definicoes.csv').open(encoding='utf-8',newline='')))
blob=(r/'cartao/drive-dtc/library.bin').read_bytes()
assert len(rows)==m['definitions']==struct.unpack_from('<I',blob,16)[0]==30918
assert len(blob)==m['bytes'] and hashlib.sha256(blob).hexdigest()==m['sha256']
assert zlib.crc32(blob[:76])==struct.unpack_from('<I',blob,76)[0]
assert zlib.crc32('\n'.join(m['scopes']).encode())==m['catalogCRC']
assert len({(x['scope'],x['code']) for x in rows})==len(rows)
assert len({x['code'] for x in rows})==m['uniqueCodes'] and sum(bool(x['pt']) for x in rows)==m['portugueseReviewed']
assert all(re.fullmatch('[PCBU][0-3][0-9A-F]{3}',x['code']) and x['code']!='P0000' and 0<len(x['en'])<=320 for x in rows)
assert all('reserved' not in x['en'].lower() and x['en']!=x['code'] and x['scope']!='OTHER' for x in rows)
index={(x['scope'],x['code']):x for x in rows}
assert 'Cylinder Deactivation' in index['GENERIC','P3400']['en']
assert 'cilindro 10' in index['GENERIC','P0310']['pt'] and not index['GENERIC','P020A']['pt']
assert 'aquecedor' in index['GENERIC','P0141']['pt'] and 'sensor 2' in index['GENERIC','P0141']['pt']
assert all(any(x['scope']==scope for x in rows) for scope in ['FORD','VOLKSWAGEN','FIAT','HONDA','HYUNDAI'])
assert all(x['source'] in ['1','2','3'] for x in rows)
credits_at=struct.unpack_from('<I',blob,40)[0]
prefix=b'\nDRIVE_DTC_CREDITS_V1\n';assert blob[credits_at:].startswith(prefix)
credits=json.loads(blob[credits_at+len(prefix):]);licenses=credits['licenseTexts']
assert any('ODbL' in x for x in licenses) and any('DbCL' in x for x in licenses)
assert sum(map(len,licenses.values()))>35000 and len(credits['sources'])==3
inputs=json.loads(gzip.decompress((b/'fontes_normalizadas.json.gz').read_bytes()))
assert len(inputs)>50000 and all(x['source'] in [1,2,3] for x in inputs)
assert m['discarded']['placeholder']>6000 and m['conflicts']>5000
print(f"Dataset: {len(rows)} definitions, {m['uniqueCodes']} distinct codes, {m['scopeCount']} contexts; placeholders removed, decimal-cylinder translations, provenance and full licenses retained in runtime binary.")
