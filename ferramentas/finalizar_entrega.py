from pathlib import Path
import hashlib,json,struct,shutil,sys,re,zipfile
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_1_9_DESENVOLVIMENTO')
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
report={'status': 'candidato de teste - nao gravado no aparelho', 'firmware': '3.1.9', 'ui': '3.0.3', 'githubPublished': False, 'partitionLayout': 'esp32-classic-recovery-v1', 'hostSuites': 43, 'checks': ['two ESP32 SDK compilations; exact source-vs-build match; actual partition slot limits', '48 HMI pages audited; no Nextion event delay/while/for; HMI and TFT identical to 3.1.8', '40 backgrounds pixel-exact; controls/events and 22 button caption layers preserved', '20 C regression suites covering OBD signals, racing, profiles, statistics, DTC/freeze frame, dates, upload and panel policies', 'maintenance policy: 4096 guards and 340 reset boundaries; actual installer mock SDK: 78 fault scenarios', 'actual setup body with fake IO: 16 credential/pending-phase combinations; offline idle boot', 'clock policy, blocked/working NTP, cancellation, certificate bundle retained', 'actual network dispatcher: slow response, stale tickets, cancel/back, protected flash phases, throttled activity, real download percentage', 'single worker-owned HTTPS session: stable callback lifetime; API reuse; stale socket retry; expiry; Connection close; incomplete body; token not forwarded to CDN; certificate errors and 401 preserved', 'release JSON streamed with bounded allocator; latest object; version policy prevents downgrade; equal version compares all components', 'manifest cache: current release size/SHA proof, tampered/truncated/stale rejection, best-effort failure, cancellation; job.json not altered', 'component inspection: only hash SD payloads needed by the actual update plan', 'actual SD download: partial writes, 512-byte chunks, bounded 1 MHz retry, cleanup/remount, cancellation, network failure, no space, SHA mismatch', 'main UI output: over-8-KB frames, UART backpressure, generation invalidation, input ordering, stalled UART timeout, 10000 ring wraps; raw bridge buffering unchanged', 'nonblocking REC finalization states: active/pending/closing/failed/ready', 'native Nextion page/text cache and mixed control/touch packets retained; async timing probes', 'no production OBD decoder/formula changes; fixed UI queue adds about 6 KB BSS'], 'observedPhysicalLog': {'sourceFile': 'DRIVE_monitor_20261114_102048.log', 'sourceFirmware': '3.1.8', 'touchProcessingMs': [15, 2, 27], 'nextionResponseMs': [264, 116, 96, 97, 22, 35, 22, 97], 'wifiAssociationMs': 3089, 'tlsOpenMs': [2429, 2065, 559], 'physicalTestOf319': False, 'limitations': ['Sample does not measure finger-to-screen end-to-end latency.', 'No evidence of panic/brownout in this capture; freezes outside the capture are not excluded.', 'No credentials or raw log included.']}, 'pending': ['physical touch-to-visual timing on 3.1.9; Wi-Fi/HTTPS reuse on user network', 'main heap after Bluetooth/REC with additional fixed queue', 'physical SD write and full Wi-Fi/Nextion update', 'physical cancellation, network change and idle session behavior', 'real power-loss recovery tests', 'USB boot confirmation and physical display visual check'], 'latencyPhysicalValidation': False, 'sdWritePhysicalValidation': False, 'latestOnly': True, 'hmiChanged': False}
report.update(partitions=rows,firmwareBytes=(out/'firmware.bin').stat().st_size,recoveryBytes=(out/'recovery.bin').stat().st_size,tftBytes=len(tft))
(r/'VALIDACAO_3_1_9.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
suite=json.loads((r/'testes/RESULTADO_3_1_9.json').read_text(encoding='utf-8'));assert len(suite)==43 and all(x['pass'] for x in suite)
files=[]
for folder in ['firmware','recovery','instalacao']:
 files.extend(p for p in (r/folder).rglob('*') if p.is_file())
files.extend(r/'ihm'/name for name in ['EPROJECTS_DRIVE_3_0_3.HMI','EPROJECTS_DRIVE_3_0_3.tft','INTERFACE_3_0_3.json'])
files.extend(p for p in (r/'ferramentas').iterdir() if p.is_file() and p.suffix in ['.ps1','.py','.exe','.log','.yaml'])
files.extend(p for folder in ['testes','previas'] for p in (r/folder).rglob('*') if p.is_file() and p.suffix not in ['.exe','.pyc'] and '__pycache__' not in p.parts)
files.append(r/'LEIA_PRIMEIRO_3_1_9.md')
files.append(r/'ferramentas/DEPENDENCIAS.json')
files.extend([r/'LEIA_PRIMEIRO_3_1_9.md',r/'VALIDACAO_3_1_9.json',r/'testes/test_sd_update_policy.cpp',r/'testes/test_update_experience.cpp'])
for p in files:
 if p.suffix in ['.ino','.cpp','.h','.py','.ps1','.md']:
  text=p.read_text(encoding='utf-8-sig');assert not re.search(r'github_pat_[A-Za-z0-9_]{15,}|ghp_[A-Za-z0-9]{15,}',text),p
files=[p for p in files if p.stat().st_size>0 and p.name!='pacote_resultado.log']
checks=[{'path':p.relative_to(r).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'size':p.stat().st_size} for p in sorted(set(files))]
(r/'SHA256SUMS.json').write_text(json.dumps(checks,indent=2)+'\n',encoding='utf-8');files.append(r/'SHA256SUMS.json')
package=r.parent/'DRIVE_3_1_9_WIFI_SD_TESTE.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):archive.write(p,p.relative_to(r))
with zipfile.ZipFile(package) as archive:assert archive.testzip() is None
source=r.parent/'DRIVE_3_1_9_WIFI_SD_FONTES.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):
  if p.suffix not in ['.bin','.tft','.exe','.log'] and p.name!='SHA256SUMS.json':archive.write(p,p.relative_to(r))
print(json.dumps(report,indent=2,ensure_ascii=False));print('PACOTE',package,package.stat().st_size,hashlib.sha256(package.read_bytes()).hexdigest());print('FONTES',source,source.stat().st_size)
