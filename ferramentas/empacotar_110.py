from pathlib import Path
import hashlib,json,zipfile,argparse,shutil
r=Path(__file__).resolve().parent.parent
ap=argparse.ArgumentParser();ap.add_argument('--tft');args=ap.parse_args()
tft=r/'ihm/EPROJECTS_DRIVE_1_1_0.tft'
if args.tft:
 src=Path(args.tft);assert src.is_file();assert 14_000_000<src.stat().st_size<=16*1024*1024
 if src.resolve()!=tft.resolve():shutil.copy2(src,tft)
complete=tft.exists()
manifest={'version':'1.1.0','ui_version':'1.1.0','firmware_compiled':True,'tft_compiled':complete,'installed':False,'hardware_validated':False,'firmware_program_bytes':1313259,'global_variables_bytes':69448,'partition':'huge_app 3MB no OTA','themes':['laranja','azul','verde','branco'],'ui':json.loads((r/'testes/validacao_1_1_0.json').read_text()),'themes_tests':json.loads((r/'testes/temas_110.json').read_text()),'racing_tests':json.loads((r/'testes/racing_110.json').read_text()),'regressions':json.loads((r/'testes/resumo_testes_1_0_15.json').read_text()),'source_build_match':json.loads((r/'testes/fontes_compiladas_110.json').read_text()),'limitations':['Validacao fisica no aparelho/veiculo pendente.','Suporte OBD preservado da 1.0.20; nao ha novos sensores implementados nesta entrega.','Avisos/conexao/luzes de troca preservam cores semanticas.']}
manifest['ui']['HMI_compile']='COMPILED' if complete else 'PENDING'
manifest['nextion_compile']=json.loads((r/'testes/compilacao_nextion_110.json').read_text(encoding='utf-8')) if complete else None
manifest['compiled_files']=[]
for p in sorted((r/'instalacao/principal').glob('*.bin'))+([tft] if complete else []):
 manifest['compiled_files'].append({'file':p.relative_to(r).as_posix(),'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
manifest['source_sha256']={p.relative_to(r).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted((r/'firmware/NextionBluetooth').iterdir()) if p.suffix in ['.ino','.cpp','.h']}
hmi=r/'ihm/EPROJECTS_DRIVE_1_1_0.HMI';manifest['hmi_source_sha256']=hashlib.sha256(hmi.read_bytes()).hexdigest()
(r/'MANIFESTO.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding='utf-8')
files=[]
for name in ['README.md','LEIA-ME_1_1_0.md','GRAVAR_UNIDADE.cmd','LIBERAR_ENVIO.cmd','MANIFESTO.json','signals.json']:files.append(r/name)
for folder in ['firmware/NextionBluetooth','instalacao/principal']:
 files += [p for p in (r/folder).iterdir() if p.suffix in ['.ino','.h','.cpp','.bin']]
files += [hmi]+([tft] if complete else [])
for name in ['criar_bluetooth.py','criar_drive_1_1_0.py','hmi_binario.py','modelo_base.HMI','modern_theme.py']:files.append(r/'ihm/projeto'/name)
for name in ['arduino-cli.yaml','preparar_envio.ps1','empacotar_110.py']:files.append(r/'ferramentas'/name)
for folder in ['tema0','tema1','tema2','tema3']:files += list((r/'assets'/folder).glob('*.png'))
files += [r/'assets/layouts_1_1_0.json',r/'assets/theme_1_1_0.json']
files += list((r/'output/pdf').glob('*.pdf'))+[r/'documentacao/gerar_guia_110.py']
exclude={'renderizar_1_0_14.py','verificar_1_0_14.py','verificar_clock_real.py','verificar_painel_15.py','verificar_manual_20.py','verificar_estatisticas_16.py','verificar_freeze_19.py','verificar_km_20.py','testar_ui_15.py'}
for p in (r/'testes').iterdir():
 if p.name in exclude or not p.is_file():continue
 if p.suffix in ['.c','.h','.py']:files.append(p)
 elif p.suffix in ['.json','.log'] and (any(x in p.name for x in ['110','1_1_0','baseline_']) or p.name in ['resumo_testes_1_0_15.json','regressoes_1_0_15.log','troca_1_0_17.json','replacement_actual_1_0_17.log']):files.append(p)
files=sorted(set(files));assert all(p.is_file() for p in files)
name='EPROJECTS_DRIVE_1_1_0_Pacote.zip' if complete else 'EPROJECTS_DRIVE_1_1_0_SEM_TFT.zip'
archive=r.parent/name
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for p in files:z.write(p,Path(r.name)/p.relative_to(r))
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for p in files:assert z.read((Path(r.name)/p.relative_to(r)).as_posix())==p.read_bytes(),p
report={'archive':str(archive),'complete':complete,'files':len(files),'bytes':archive.stat().st_size,'sha256':hashlib.sha256(archive.read_bytes()).hexdigest(),'zip_crc_and_files':'PASS'}
(r/'testes/pacote_110.json').write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report,indent=2))
