from pathlib import Path
import hashlib,json,struct,shutil,sys,re,zipfile
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_1_10_DESENVOLVIMENTO')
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
report={'status': 'candidato de teste - nao gravado no aparelho', 'firmware': '3.1.10', 'ui': '3.0.3', 'githubPublished': False, 'partitionLayout': 'esp32-classic-recovery-v1', 'hostSuites': 44, 'hmiChanged': False, 'observedPhysicalUpdate319': {'input': 'LOG NOVO PARA ATUALIZAR PARA A 3.1.9.log', 'sourceSha256': '9e8be75e5ff1d1d079eeef4177b3c57a6569f9a347cfe29e72a074266c1744ac', 'updaterBefore319': True, 'target': '3.1.9', 'httpFileSizes': [1446496, 1239808], 'writeErrors': ['OTA SD: escrita falhou offset=314880 pedido=512 gravado=0 posicao=4294967295 errno=5'], 'storageErrorCount': 1, 'initialSdHz': 4000000, 'successfulRetryHz': 1000000, 'confirmedFiles': ['OTA SD: arquivo confirmado bytes=1446496', 'OTA SD: arquivo confirmado bytes=1239808'], 'newMaintenanceConfirmed': True, 'updateCompletePhase4': True, 'newMainBootConfirmed': True, 'heapAfterREC': 27536, 'largestBlockAfterREC': 26612, 'panicBrownout': False, 'garbledLineObserved': True, 'garbledLineCause': 'undetermined from text capture', 'wireLengthCmUserApprox': 10, 'notes': ['Initial phase=7 SD=0 status occurs before SD mount; subsequent phase=4 SD=1 confirms recovery completes.', 'SW_CPU_RESET entries align with main/maintenance handoff and final panel restart.', 'Slow 1515 ms display response is a latency sample, not evidence of a failed installation.', 'Success at 1 MHz does not prove physical cause or universal reliability.'], 'powerUserConfirmed': 'Nextion via ESP 5V/VIN from USB; SD via ESP 3.3V'}, 'checks': ['two ESP32 SDK compilations and exact staged source checks', 'real partition limits, table equality, HMI identity and TFT size/header', '44 host suites including all previous feature regressions', 'SD clock migration: 4 MHz/invalid -> 1 MHz; saved 400 kHz retained; same policy in both apps', 'actual downloader: partial writes, one 400 kHz restart, persistent fault, cancellation, network failure, no space, SHA mismatch, stale .part cleanup', 'actual maintenance installer with mock SDK: 80 fault/reset/clock scenarios', '48 HMI pages unchanged, no delay/while/for events; 40 backgrounds pixel-exact and 22 caption layers preserved', 'all TLS, manifest cache, latest-only policy, network cancellation and paced UI regressions retained'], 'hardwareValidationOf3110': False, 'pending': ['physical repeated SD writes and complete update with conservative clocks', 'power integrity verification while Wi-Fi, display and card share USB-powered controller', 'real power-cut tests', 'cause of corrupted USB text line not determined from capture'], 'latestOnly': True}
report.update(partitions=rows,firmwareBytes=(out/'firmware.bin').stat().st_size,recoveryBytes=(out/'recovery.bin').stat().st_size,tftBytes=len(tft))
(r/'VALIDACAO_3_1_10.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
suite=json.loads((r/'testes/RESULTADO_3_1_10.json').read_text(encoding='utf-8'));assert len(suite)==44 and all(x['pass'] for x in suite)
files=[]
for folder in ['firmware','recovery','instalacao']:
 files.extend(p for p in (r/folder).rglob('*') if p.is_file())
files.extend(r/'ihm'/name for name in ['EPROJECTS_DRIVE_3_0_3.HMI','EPROJECTS_DRIVE_3_0_3.tft','INTERFACE_3_0_3.json'])
files.extend(p for p in (r/'ferramentas').iterdir() if p.is_file() and p.suffix in ['.ps1','.py','.exe','.log','.yaml'])
files.extend(p for folder in ['testes','previas'] for p in (r/folder).rglob('*') if p.is_file() and p.suffix not in ['.exe','.pyc'] and '__pycache__' not in p.parts)
files.append(r/'LEIA_PRIMEIRO_3_1_10.md')
files.append(r/'ferramentas/DEPENDENCIAS.json')
files.extend([r/'LEIA_PRIMEIRO_3_1_10.md',r/'VALIDACAO_3_1_10.json',r/'testes/test_sd_update_policy.cpp',r/'testes/test_update_experience.cpp'])
for p in files:
 if p.suffix in ['.ino','.cpp','.h','.py','.ps1','.md']:
  text=p.read_text(encoding='utf-8-sig');assert not re.search(r'github_pat_[A-Za-z0-9_]{15,}|ghp_[A-Za-z0-9]{15,}',text),p
files=[p for p in files if p.stat().st_size>0 and p.name!='pacote_resultado.log']
checks=[{'path':p.relative_to(r).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'size':p.stat().st_size} for p in sorted(set(files))]
(r/'SHA256SUMS.json').write_text(json.dumps(checks,indent=2)+'\n',encoding='utf-8');files.append(r/'SHA256SUMS.json')
package=r.parent/'DRIVE_3_1_10_WIFI_SD_TESTE.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):archive.write(p,p.relative_to(r))
with zipfile.ZipFile(package) as archive:assert archive.testzip() is None
source=r.parent/'DRIVE_3_1_10_WIFI_SD_FONTES.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):
  if p.suffix not in ['.bin','.tft','.exe','.log'] and p.name!='SHA256SUMS.json':archive.write(p,p.relative_to(r))
print(json.dumps(report,indent=2,ensure_ascii=False));print('PACOTE',package,package.stat().st_size,hashlib.sha256(package.read_bytes()).hexdigest());print('FONTES',source,source.stat().st_size)
