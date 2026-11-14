from pathlib import Path
import hashlib,json,struct,shutil,sys,re,zipfile
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_1_11_DESENVOLVIMENTO')
for sketch,build in [('firmware/NextionBluetooth','build_painel'),('recovery/DriveRecovery','build_recovery')]:
 for p in (r/sketch).iterdir():
  if p.suffix in ['.h','.cpp','.ino']:
   staged=r/'ferramentas'/build/'sketch'/(p.name+'.cpp' if p.suffix=='.ino' else p.name)
   assert staged.exists(),str(staged)
   source=p.read_text(encoding='utf-8-sig')
   compiled=staged.read_text(encoding='utf-8-sig')
   if p.suffix=='.ino':assert all(line in compiled for line in source.splitlines() if line.strip()),p
   else:
    cleaned='\n'.join(line for line in compiled.splitlines() if not line.startswith('#line '))
    assert source.strip()==cleaned.strip(),p
print('Fontes correspondem aos builds finais')
b=r/'ferramentas/build_painel';rec=r/'ferramentas/build_recovery';out=r/'instalacao';out.mkdir(exist_ok=True)
assert (b/'NextionBluetooth.ino.bin').stat().st_size<=0x1c0000
assert (rec/'DriveRecovery.ino.bin').stat().st_size<=0x140000
assert (b/'NextionBluetooth.ino.partitions.bin').read_bytes()==(rec/'DriveRecovery.ino.partitions.bin').read_bytes()
rows=[];partition=(b/'NextionBluetooth.ino.partitions.bin').read_bytes()
for off in range(0,len(partition),32):
 row=partition[off:off+32]
 if row[:2]!=b'\xaa\x50':break
 _,ty,sub,address,size,label,flags=struct.unpack('<HBBII16sI',row)
 rows.append((label.split(b'\0')[0].decode(),address,size,ty,sub))
assert ('rescue',0x10000,0x140000,0,0) in rows
assert ('drive',0x150000,0x1c0000,0,16) in rows
assert ('spiffs',0x310000,0xe0000,1,130) in rows
for src,name in [(b/'NextionBluetooth.ino.bin','firmware.bin'),(rec/'DriveRecovery.ino.bin','recovery.bin'),(b/'NextionBluetooth.ino.bootloader.bin','bootloader.bin'),(b/'NextionBluetooth.ino.partitions.bin','partitions.bin')]:shutil.copy2(src,out/name)
(out/'otadata-inicial.bin').write_bytes(bytes([255])*8192)
shutil.copy2(r'C:\Users\Elidi\AppData\Local\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe',r/'ferramentas/esptool.exe')
sys.path.insert(0,r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_GitHub\ihm\projeto');import hmi_binario as h
z=h.read_hmi((r/'ihm/EPROJECTS_DRIVE_3_0_3.HMI').read_bytes())
assert b'ui=3003' in z['Program.s'] and b'uisig=142362085' in z['Program.s']
for i in range(48):h.read_page(z[f'{i}.pa'])
tft=(r/'ihm/EPROJECTS_DRIVE_3_0_3.tft').read_bytes()
assert tft[:6]==bytes([0,1,68,78,120,69]) and struct.unpack_from('<I',tft,60)[0]==len(tft) and len(tft)<15500000
print('IHM 3.0.3: 48 paginas, TFT exportado e cabecalho conferido')
report={'status': 'candidato de teste - nao gravado no aparelho', 'firmware': '3.1.11', 'ui': '3.0.3', 'githubPublished': False, 'partitionLayout': 'esp32-classic-recovery-v1', 'hostSuites': 47, 'hmiChanged': False, 'checks': ['two ESP32 SDK compilations with final staged source comparison; actual partition limits', 'native persistent card labels and units; all native updates before raw sprites; periodic caption repair', 'actual renderPanel plus production numeric drawing/formatting: 186 layout/signal combinations, stable readings, unknown/unsupported/no-data transitions, zero/decimal, pagination', 'conservative host underlay model reproduces prior transient-caption loss; not a complete Nextion emulator', 'actual header renderer: 36 cases; elapsed time, text geometry, previous/next/REC boxes; no title/status overlap; actual HmiGesture packets including zero release', 'actual handoff functions: partition/NVS/boot-selection failure; feedback and flush before reboot; no exit during protected flash phases', 'one-shot markers plus software reset required; warm return skips baud detection and 600 ms; warm entry skips 1200 ms; cold/USB paths preserved', 'all existing OBD, racing, profiles, diagnostics, recordings, network, SD and update regressions retained', 'real maintenance installer with mock SDK: 80 fault scenarios', '48 HMI pages, 40 pixel-exact backgrounds, 22 caption layers; HMI/TFT identical to 3.1.10'], 'hardwareValidation': False, 'pending': ['physical caption visibility for 1-6 items and profile changes', 'physical REC and pager taps, elapsed-time readability', 'measured transition latency and real Bluetooth reconnect', 'shared USB power/SD stability and full update', 'real power-cut recovery'], 'latestOnly': True}
report.update(partitions=rows,firmwareBytes=(out/'firmware.bin').stat().st_size,recoveryBytes=(out/'recovery.bin').stat().st_size,tftBytes=len(tft))
(r/'VALIDACAO_3_1_11.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
suite=json.loads((r/'testes/RESULTADO_3_1_11.json').read_text(encoding='utf-8'));assert len(suite)==47 and all(x['pass'] for x in suite)
files=[]
for folder in ['firmware','recovery','instalacao']:
 files.extend(p for p in (r/folder).rglob('*') if p.is_file())
files.extend(r/'ihm'/name for name in ['EPROJECTS_DRIVE_3_0_3.HMI','EPROJECTS_DRIVE_3_0_3.tft','INTERFACE_3_0_3.json'])
files.extend(p for p in (r/'ferramentas').iterdir() if p.is_file() and p.suffix in ['.ps1','.py','.exe','.log','.yaml'])
files.extend(p for folder in ['testes','previas'] for p in (r/folder).rglob('*') if p.is_file() and p.suffix not in ['.exe','.pyc'] and '__pycache__' not in p.parts)
files.append(r/'LEIA_PRIMEIRO_3_1_11.md')
files.append(r/'ferramentas/DEPENDENCIAS.json')
files.extend([r/'LEIA_PRIMEIRO_3_1_11.md',r/'VALIDACAO_3_1_11.json',r/'testes/test_sd_update_policy.cpp',r/'testes/test_update_experience.cpp'])
for p in files:
 if p.suffix in ['.ino','.cpp','.h','.py','.ps1','.md']:
  text=p.read_text(encoding='utf-8-sig');assert not re.search(r'github_pat_[A-Za-z0-9_]{15,}|ghp_[A-Za-z0-9]{15,}',text),p
files=[p for p in files if p.stat().st_size>0 and p.name!='pacote_resultado.log']
checks=[{'path':p.relative_to(r).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'size':p.stat().st_size} for p in sorted(set(files))]
(r/'SHA256SUMS.json').write_text(json.dumps(checks,indent=2)+'\n',encoding='utf-8');files.append(r/'SHA256SUMS.json')
package=r.parent/'DRIVE_3_1_11_WIFI_SD_TESTE.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):archive.write(p,p.relative_to(r))
with zipfile.ZipFile(package) as archive:assert archive.testzip() is None
source=r.parent/'DRIVE_3_1_11_WIFI_SD_FONTES.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):
  if p.suffix not in ['.bin','.tft','.exe','.log'] and p.name!='SHA256SUMS.json':archive.write(p,p.relative_to(r))
print(json.dumps(report,indent=2,ensure_ascii=False));print('PACOTE',package,package.stat().st_size,hashlib.sha256(package.read_bytes()).hexdigest());print('FONTES',source,source.stat().st_size)
