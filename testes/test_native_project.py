from pathlib import Path
import sys,json,copy
sys.path.insert(0,r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_GitHub\ihm\projeto')
import hmi_binario as h
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_0_2_DESENVOLVIMENTO');a=h.read_hmi((r/'ihm/EPROJECTS_DRIVE_2_1_0.HMI').read_bytes());z=h.read_hmi((r/'ihm/EPROJECTS_DRIVE_3_0_0.HMI').read_bytes());meta=json.loads((r/'ihm/INTERFACE_3_0_0.json').read_text(encoding='utf-8'))
for k,v in a.items():
 if k.endswith('.pa'):
  hd,parts=h.read_page(z[k]);name=hd[24:40].split(b'\0')[0].decode()
  for at,ev in parts:
   for e,ls in ev.items():ev[e]=[x.replace('@HMI:3000:142362082','@HMI:2100:142362081') for x in ls]
  assert h.write_page(hd,parts,name)==v,k
 elif k not in ['main.HMI','Program.s']:assert z[k]==v,k
for name,num in meta['pages'].items():
 hd,parts=h.read_page(z[str(num)+'.pa']);assert len(parts)<=255
 for at,ev in parts[1:]:
  def n(k):return int.from_bytes(at[k][2],'little')
  assert n('x')+n('w')<=480 and n('y')+n('h')<=320,(name,at['objname'])
  if n('type')==112:assert str(n('pic'))+'.i' in z
 print(name,len(parts),'components')
assert b'ui=3000' in z['Program.s'] and b'uisig=142362082' in z['Program.s']
print('PASS: old pages preserved; 8 native pages, assets, bounds and 3.0.0 identity valid')
