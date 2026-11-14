from pathlib import Path
import io,struct,json,hashlib
from PIL import Image
import hmi_binario as h
r=Path(__file__).resolve().parent.parent
fixture=json.loads((r/'testes/compact_baseline.json').read_text(encoding='utf-8'))
new=h.read_hmi((r/'ihm/EPROJECTS_DRIVE_3_0_3.HMI').read_bytes());checked=0
for key,original in fixture.items():
 if int(key[:-3])>=40:continue
 nh,np=h.read_page(new[key]);state=original['pageState']
 if 'background' in original:
  canvas=Image.new('RGB',(480,320),(8,12,16))
  for name in [b'pBaseTop',b'pBaseBody']:
   at=next(x for x,e in np if x['objname'][2]==name);n=lambda k:int.from_bytes(at[k][2],'little');raw=new[str(n('pic'))+'.is'];im=Image.open(io.BytesIO(raw[raw.index(b'\x89PNG'):])).convert('RGB');canvas.paste(im,(n('x'),n('y')))
  pixels=b''.join(struct.pack('<H',((p[0]>>3)<<11)|((p[1]>>2)<<5)|(p[2]>>3)) for p in canvas.transpose(Image.Transpose.ROTATE_270).get_flattened_data())
  assert hashlib.sha256(pixels).hexdigest()==original['background'],key
  np=[p for p in np if p[0]['objname'][2] not in [b'pBaseTop',b'pBaseBody']]
  for k,v in state.items():h.set_attr(np[0][0],k,v)
  checked+=1
 assert len(np)==len(original['components'])
 for i,(a,e) in enumerate(np):
  h.set_attr(a,'id',i)
  for ev,ls in e.items():e[ev]=[s.replace('@HMI:3003:142362085','@HMI:3001:142362083') for s in ls]
  assert hashlib.sha256(h.write_component(a,e)).hexdigest()==original['components'][i],(key,i)
assert checked==40
assert b'ui=3003' in new['Program.s'] and b'uisig=142362085' in new['Program.s']
tft=(r/'ihm/EPROJECTS_DRIVE_3_0_3.tft').read_bytes();assert struct.unpack_from('<I',tft,60)[0]==len(tft)<15500000
print('PASS: 40 backgrounds pixel-exact; base-page controls/events preserved; TFT under 15.5 MB.')
