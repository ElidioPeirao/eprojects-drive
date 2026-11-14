from pathlib import Path
import subprocess,os,json,concurrent.futures
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_2_1_DESENVOLVIMENTO'); t=r/'testes'
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH'];env['PYTHONIOENCODING']='utf-8'
compiler=Path(r'C:\msys64\ucrt64\bin')
def run(p):
 exe=p.with_suffix('.exe');args=[str(compiler/('gcc.exe' if p.suffix=='.c' else 'g++.exe')), '-std=c11' if p.suffix=='.c' else '-std=c++17',str(p),'-o',str(exe),'-lm']
 if p.name=='test_network_ui.cpp':args+=['-pthread']
 if p.name=='test_maintenance_driver.cpp':args+=['-I',str(t/'mock_sdk')]
 if p.name in ['test_dtc_library_service.cpp','test_dtc_library_ui.cpp']:args+=['-I',str(t/'dtc_mock_sdk')]
 c=subprocess.run(args,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace');out=c.stdout+c.stderr
 code=c.returncode
 if not code:
  result=subprocess.run([str(exe)],env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=30);code=result.returncode;out+=result.stdout+result.stderr
 p.with_suffix('.log').write_text(out,encoding='utf-8');return {'test':p.name,'pass':code==0,'exit':code}
assert (r/'firmware/NextionBluetooth/SdClockPolicy.h').read_bytes()==(r/'recovery/DriveRecovery/SdClockPolicy.h').read_bytes()
# The host fixtures execute function bodies extracted from the current firmware.
jobs=(r/'recovery/DriveRecovery/NetworkJobs.h').read_text(encoding='utf-8')
ui=(r/'recovery/DriveRecovery/NetworkUi.h').read_text(encoding='utf-8')
main=(r/'recovery/DriveRecovery/DriveRecovery.ino').read_text(encoding='utf-8')
for fixture,actual in [('test_cache_inspection.cpp',jobs[jobs.index('inline bool inspect('):jobs.index('\nstruct LibraryAccess')]),('test_manifest_cache.cpp',jobs[jobs.index('inline bool hasManifestProof('):jobs.index('\ninline bool json(')]),('test_sd_download.cpp',jobs[jobs.index('enum DownloadResult{'):jobs.index('\ninline bool inspect(')]),('test_release_filter.cpp',jobs[jobs.index('class HttpJsonReader {'):jobs.index('\ninline bool hasManifestProof(')]),('test_http_worker.cpp',jobs[jobs.index('struct HttpConnection {'):jobs.index('\ninline bool connect(')]),('test_worker_connect.cpp',jobs[jobs.index('inline bool connect('):jobs.index('\ninline bool scan(')]),('test_recovery_boot.cpp',main[main.index('void setup(){'):main.index('\nvoid loop(){')]),('test_network_ui.cpp',ui[ui.index('bool submitNetwork('):ui.index('\nvoid beginBrowse')]),('test_network_ui.cpp',ui[ui.index('void cancelToHome(){'):ui.index('void networkTick(){')]),('test_network_ui.cpp',ui[ui.index('void networkTick(){'):].strip())]:
 assert actual in (t/fixture).read_text(encoding='utf-8'), 'Host fixture must match source: '+fixture
panel=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
assert panel[panel.index('UiCommandQueue uiOutput;'):panel.index('\nUpdateAccess updateAccess')] in (t/'test_ui_output.cpp').read_text(encoding='utf-8')
assert panel[panel.index('void command(const String &s)'):panel.index('\nvoid text(')] in (t/'test_ui_output.cpp').read_text(encoding='utf-8')
assert panel[panel.index('void renderPanel(){'):panel.index('\n// Janela sobre o painel atual:',panel.index('void renderPanel(){'))] in (t/'test_panel_captions.cpp').read_text(encoding='utf-8')
assert main[main.index('void startPanel(){'):main.index('\nvoid recover(){')] in (t/'test_handoff.cpp').read_text(encoding='utf-8')
assert (r/'firmware/NextionBluetooth/SdUpdateEntry.h').read_text(encoding='utf-8').split('inline bool enterSdUpdater(',1)[1] in (t/'test_handoff.cpp').read_text(encoding='utf-8')
rec=(r/'firmware/NextionBluetooth/RecorderGraphUi.h').read_text(encoding='utf-8')
assert rec[rec.index('UiBox recordingHeaderBox(){'):rec.index('\nvoid recordingStep(')] in (t/'test_panel_header.cpp').read_text(encoding='utf-8')
assert ui[ui.index('bool acceptLibraryResult('):ui.index('\nvoid acceptNetworkResult(')] in (t/'test_dtc_library_ota.cpp').read_text(encoding='utf-8')
files=sorted(t.glob('test_*.c'))+sorted(t.glob('test_*.cpp'))
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:results=list(pool.map(run,files))
for name in ['test_button_layers.py','test_optimized_backgrounds.py','test_native_project.py','test_dtc_dataset.py']:
 p=t/name;c=subprocess.run([r'C:\Users\Elidi\AppData\Local\Programs\Python\Python313\python.exe',str(p)],env=env,cwd=t,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=120);p.with_suffix('.log').write_text(c.stdout+c.stderr,encoding='utf-8');results.append({'test':name,'pass':c.returncode==0,'exit':c.returncode})
(t/'RESULTADO_3_2_1.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
print('Passed',sum(x['pass'] for x in results),'of',len(results))
for x in results:
 if not x['pass']:print(x);print((t/Path(x['test']).with_suffix('.log')).read_text(encoding='utf-8')[:1800])
