from pathlib import Path
import hashlib,json,struct,shutil,sys,re,zipfile
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_1_8_DESENVOLVIMENTO')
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
report={'status':'candidato de teste - nao gravado no aparelho','firmware':'3.1.8','ui':'3.0.3','githubPublished':False,'partitionLayout':'esp32-classic-recovery-v1','partitions':rows,'firmwareBytes':(out/'firmware.bin').stat().st_size,'recoveryBytes':(out/'recovery.bin').stat().st_size,'tftBytes':(r/'ihm/EPROJECTS_DRIVE_3_0_3.tft').stat().st_size,'checks':['duas compilacoes','fontes vs build','limites reais de particao','Nextion Editor: compiled/exported by user; header verified; 40 backgrounds pixel-exact; all controls/events preserved','policy host tests','minimum version and ETA tests','keyboard geometry and touch packet tests','20 C regression suites','maintenance policy: 4096 guards and 340 reset boundaries','real installer with mock SDK: 78 fault scenarios','actual setup body with fake IO: 16 saved-credential/pending-phase combinations; idle boot offline','clock fallback, saved UTC and HTTP Date validation','actual worker connect with fake IO: blocked NTP, available NTP, network failure, cancel','actual UI dispatcher: delayed response, stale/cancelled result, queue full, ticket rollover','actual streamed release filter: 144105 bytes to 725 bytes, bounded allocator, chunks 1/7/1024, OOM, cancellation, incomplete JSON, wrong schema, trailing data','3.1.6 live API filter metrics retained; filter/parser unchanged in 3.1.8','actual NativeUi.h with fake serial: progress message update 2 commands instead of 11 on page reload; unchanged fields omitted; shrink/empty lists and keyboard transitions','display frame reader and nonblocking page timing: mixed packets, queue full, rollover','worker reuses same SSID and password, reconnects on changes; clock/certificate policy retained','latest-only API object and numeric version policy: same/newer/older, equal version verifies components, maintenance version prevents stale-NVS downgrade','actual SD downloader with mock filesystem/HTTP: partial writes, 512-byte chunks, bounded restart at 1 MHz, cleanup before remount, network/cancel/no-space/integrity cases','saved SD clock used by recovery and maintenance installer; invalid clock clamped','live /latest object filtered: 13462 bytes to 151 bytes; no credentials stored','actual HTTPS client: EOF-only bounded retry; certificate bundle required; TLS 1.2; token isolated from signed redirect; 401 and cancellation','40 base backgrounds reconstructed exactly; base controls/events preserved','software compositor reproduced old bug and verified 22 button captions after initialization','visibility order corrected and explicit caption refresh added','HTTP TX: long signed request reproduces default 512-byte truncation; 8192 URL lengths checked','previous 3.1.4 redirect probe retained as fixture; no new private network probe in 3.1.8','new project TFT guard: 16,000,000 bytes; release budget 15,500,000 bytes'],'releaseListFilter':{'liveApiInputBytes':44319,'compactOutputBytes':470,'hostParserPeakBytes':17108,'allocatorLimitBytes':32768,'physicalValidation':False},'latencyPhysicalValidation':False,'latestOnly':True,'sdWritePhysicalValidation':False,'pending':['confirmar gravacao no cartao do usuario; errno da falha original nao estava no log','testar proposta unica e aviso sem atualizacao no aparelho','confirmar reducao dos 2-3 segundos com OTA TOQUE e OTA TELA; causa fisica ainda nao medida','causa e resolucao do EOF TLS na rede do usuario; TLS 1.2 ja era padrao do SDK','download HTTPS com URLs assinadas no ESP real','teste SD/Wi-Fi/Nextion fisico','teste queda de energia','cancelamento e troca de Wi-Fi no aparelho','confirmacao USB na inicializacao real','autoatualizacao do recuperador com cortes reais','validacao visual no display fisico']}
(r/'VALIDACAO_3_1_8.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
suite=json.loads((r/'testes/RESULTADO_3_1_8.json').read_text(encoding='utf-8'));assert len(suite)==39 and all(x['pass'] for x in suite)
files=[]
for folder in ['firmware','recovery','instalacao']:
 files.extend(p for p in (r/folder).rglob('*') if p.is_file())
files.extend(r/'ihm'/name for name in ['EPROJECTS_DRIVE_3_0_3.HMI','EPROJECTS_DRIVE_3_0_3.tft','INTERFACE_3_0_3.json'])
files.extend(p for p in (r/'ferramentas').iterdir() if p.is_file() and p.suffix in ['.ps1','.py','.exe','.log','.yaml'])
files.extend(p for folder in ['testes','previas'] for p in (r/folder).rglob('*') if p.is_file() and p.suffix not in ['.exe','.pyc'] and '__pycache__' not in p.parts)
files.append(r/'LEIA_PRIMEIRO_3_1_8.md')
files.append(r/'ferramentas/DEPENDENCIAS.json')
files.extend([r/'LEIA_PRIMEIRO_3_1_8.md',r/'VALIDACAO_3_1_8.json',r/'testes/test_sd_update_policy.cpp',r/'testes/test_update_experience.cpp'])
for p in files:
 if p.suffix in ['.ino','.cpp','.h','.py','.ps1','.md']:
  text=p.read_text(encoding='utf-8-sig');assert not re.search(r'github_pat_[A-Za-z0-9_]{15,}|ghp_[A-Za-z0-9]{15,}',text),p
files=[p for p in files if p.stat().st_size>0 and p.name!='pacote_resultado.log']
checks=[{'path':p.relative_to(r).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'size':p.stat().st_size} for p in sorted(set(files))]
(r/'SHA256SUMS.json').write_text(json.dumps(checks,indent=2)+'\n',encoding='utf-8');files.append(r/'SHA256SUMS.json')
package=r.parent/'DRIVE_3_1_8_WIFI_SD_TESTE.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):archive.write(p,p.relative_to(r))
with zipfile.ZipFile(package) as archive:assert archive.testzip() is None
source=r.parent/'DRIVE_3_1_8_WIFI_SD_FONTES.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
 for p in sorted(set(files)):
  if p.suffix not in ['.bin','.tft','.exe','.log'] and p.name!='SHA256SUMS.json':archive.write(p,p.relative_to(r))
print(json.dumps(report,indent=2,ensure_ascii=False));print('PACOTE',package,package.stat().st_size,hashlib.sha256(package.read_bytes()).hexdigest());print('FONTES',source,source.stat().st_size)
