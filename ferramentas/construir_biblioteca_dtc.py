from pathlib import Path
import gzip,json,re,unicodedata,collections,struct,zlib,hashlib,csv
ROOT=Path(__file__).resolve().parent.parent
BASE=ROOT/'biblioteca'
MAX_TEXT=320

def clean(s):
 s=s.replace('�','').replace('–','-').replace('—','-').replace('’',"'").replace('“','"').replace('”','"')
 s=unicodedata.normalize('NFKD',s).encode('ascii','ignore').decode()
 return re.sub(r'\s+',' ',s).strip()
def number(c):return ('PCBU'.index(c[0])<<14)|int(c[1:],16)
def standard(c):return c[0]=='P' and (c[1] in '02' or ('P3400'<=c<='P3999')) or c[0] in 'BC' and c[1]=='0' or c[0]=='U' and c[1] in '03'
raw=json.loads(gzip.decompress((BASE/'fontes_normalizadas.json.gz').read_bytes()))
rejected=collections.Counter();conflicts=[];chosen={}
alias={'CHEVY':'CHEVROLET','LANDROVER':'LAND ROVER','MERCEDES':'MERCEDES-BENZ','OLDSMOBILE':'OLDSMOBILE'}
for row in raw:
 code=row['code'].upper().strip();scope=alias.get(row['scope'],row['scope']);title=clean(row['en']);source=row['source']
 if not re.fullmatch(r'[PCBU][0-3][0-9A-F]{3}',code) or code=='P0000':rejected['invalid_or_no_fault_code']+=1;continue
 if not title or len(title)>MAX_TEXT or re.fullmatch(r'[PCBU][0-3][0-9A-F]{3}',title):rejected['invalid_description']+=1;continue
 if re.search(r'^(?:(?:ISO[/ -]?SAE|SAE[/ -]?ISO|SAE|ISO)\s+)?(reserved|manufacturer.?controlled|not (used|defined|supported)|n/?a\b|tbd\b|no (dtc|trouble code))',title,re.I):rejected['placeholder']+=1;continue
 if scope=='OTHER':rejected['unknown_manufacturer']+=1;continue
 if source==3 and scope in ['AUDI','INFINITI']:rejected['upstream_quality_audi_causes_infiniti_copy']+=1;continue
 if scope=='GENERIC' and not standard(code):rejected['manufacturer_code_in_generic_file']+=1;continue
 # Standard definitions always take precedence over manufacturer lists.
 if scope!='GENERIC' and standard(code):rejected['standard_code_in_manufacturer_file']+=1;continue
 key=(scope,code)
 if key in chosen:
  if chosen[key]['en'].lower()!=title.lower():conflicts.append({'scope':scope,'code':code,'preferred':chosen[key]['en'],'alternative':title,'preferred_source':chosen[key]['source'],'alternative_source':source})
  continue
 chosen[key]={'scope':scope,'code':code,'en':title,'source':source}
# Manually reviewed short Portuguese titles. Other entries retain their source language.
pt={
'P0001':'Circuito do regulador A de volume de combustivel / aberto',
'P0002':'Regulador A de volume de combustivel: faixa/desempenho',
'P0003':'Circuito do regulador A de volume de combustivel: baixo',
'P0004':'Circuito do regulador A de volume de combustivel: alto',
'P0010':'Circuito do atuador A do comando de valvulas - banco 1',
'P0011':'Comando A muito avancado / desempenho - banco 1',
'P0012':'Comando A muito atrasado - banco 1',
'P0013':'Circuito do atuador B do comando de valvulas - banco 1',
'P0014':'Comando B muito avancado / desempenho - banco 1',
'P0015':'Comando B muito atrasado - banco 1',
'P0016':'Correlacao entre virabrequim e comando - banco 1, sensor A',
'P0017':'Correlacao entre virabrequim e comando - banco 1, sensor B',
'P0018':'Correlacao entre virabrequim e comando - banco 2, sensor A',
'P0019':'Correlacao entre virabrequim e comando - banco 2, sensor B',
'P0068':'Correlacao entre MAP/MAF e posicao da borboleta',
'P0069':'Correlacao entre pressao do coletor (MAP) e atmosferica',
'P0087':'Pressao do rail/sistema de combustivel muito baixa',
'P0088':'Pressao do rail/sistema de combustivel muito alta',
'P0089':'Regulador 1 de pressao de combustivel: desempenho',
'P0100':'Circuito do sensor A de fluxo de ar (MAF)',
'P0101':'Sensor A de fluxo de ar (MAF): faixa/desempenho',
'P0102':'Circuito do sensor A de fluxo de ar (MAF): sinal baixo',
'P0103':'Circuito do sensor A de fluxo de ar (MAF): sinal alto',
'P0104':'Circuito do sensor A de fluxo de ar (MAF): intermitente',
'P0105':'Circuito do sensor de pressao MAP/barometrica',
'P0106':'Sensor de pressao MAP/barometrica: faixa/desempenho',
'P0107':'Circuito do sensor de pressao MAP/barometrica: baixo',
'P0108':'Circuito do sensor de pressao MAP/barometrica: alto',
'P0109':'Circuito do sensor de pressao MAP/barometrica: intermitente',
'P0110':'Circuito do sensor 1 de temperatura do ar de admissao',
'P0111':'Temperatura do ar de admissao, sensor 1: faixa/desempenho',
'P0112':'Temperatura do ar de admissao, sensor 1: sinal baixo',
'P0113':'Temperatura do ar de admissao, sensor 1: sinal alto',
'P0114':'Temperatura do ar de admissao, sensor 1: intermitente',
'P0115':'Circuito do sensor 1 de temperatura do motor',
'P0116':'Temperatura do motor, sensor 1: faixa/desempenho',
'P0117':'Temperatura do motor, sensor 1: sinal baixo',
'P0118':'Temperatura do motor, sensor 1: sinal alto',
'P0119':'Temperatura do motor, sensor 1: intermitente',
'P0120':'Circuito A do sensor de posicao da borboleta/pedal',
'P0121':'Sensor de posicao da borboleta/pedal A: faixa/desempenho',
'P0122':'Sensor de posicao da borboleta/pedal A: sinal baixo',
'P0123':'Sensor de posicao da borboleta/pedal A: sinal alto',
'P0124':'Sensor de posicao da borboleta/pedal A: intermitente',
'P0125':'Temperatura insuficiente para controle em malha fechada',
'P0128':'Motor abaixo da temperatura de regulagem do termostato',
'P0170':'Ajuste de combustivel - banco 1',
'P0171':'Mistura muito pobre - banco 1',
'P0172':'Mistura muito rica - banco 1',
'P0173':'Ajuste de combustivel - banco 2',
'P0174':'Mistura muito pobre - banco 2',
'P0175':'Mistura muito rica - banco 2',
'P0190':'Circuito A do sensor de pressao do rail de combustivel',
'P0191':'Sensor de pressao do rail A: faixa/desempenho',
'P0192':'Sensor de pressao do rail A: sinal baixo',
'P0193':'Sensor de pressao do rail A: sinal alto',
'P0194':'Sensor de pressao do rail A: intermitente',
'P0200':'Circuito dos injetores de combustivel',
'P0230':'Circuito primario da bomba de combustivel',
'P0234':'Pressao excessiva de sobrealimentacao do turbo/compressor',
'P0235':'Circuito A do sensor de pressao do turbo/compressor',
'P0236':'Sensor A de pressao do turbo/compressor: faixa/desempenho',
'P0237':'Sensor A de pressao do turbo/compressor: sinal baixo',
'P0238':'Sensor A de pressao do turbo/compressor: sinal alto',
'P0299':'Pressao insuficiente do turbo/compressor',
'P0300':'Falhas de combustao aleatorias / em multiplos cilindros',
'P0325':'Circuito do sensor 1 de detonacao - banco 1 ou sensor unico',
'P0327':'Sensor 1 de detonacao: sinal baixo - banco 1/sensor unico',
'P0328':'Sensor 1 de detonacao: sinal alto - banco 1/sensor unico',
'P0335':'Circuito A do sensor de posicao do virabrequim',
'P0336':'Sensor A do virabrequim: faixa/desempenho',
'P0337':'Sensor A do virabrequim: sinal baixo',
'P0338':'Sensor A do virabrequim: sinal alto',
'P0339':'Sensor A do virabrequim: intermitente',
'P0340':'Circuito do sensor A do comando - banco 1/sensor unico',
'P0341':'Sensor A do comando: faixa/desempenho - banco 1',
'P0342':'Sensor A do comando: sinal baixo - banco 1',
'P0343':'Sensor A do comando: sinal alto - banco 1',
'P0344':'Sensor A do comando: intermitente - banco 1',
'P0400':'Fluxo de recirculacao dos gases de escape (EGR)',
'P0401':'Fluxo insuficiente de recirculacao dos gases (EGR)',
'P0402':'Fluxo excessivo de recirculacao dos gases (EGR)',
'P0403':'Circuito A de controle da recirculacao dos gases (EGR)',
'P0404':'Controle A da EGR: faixa/desempenho',
'P0405':'Sensor A da EGR: sinal baixo',
'P0406':'Sensor A da EGR: sinal alto',
'P0410':'Sistema de injecao de ar secundario',
'P0420':'Eficiencia do catalisador abaixo do limite - banco 1',
'P0430':'Eficiencia do catalisador abaixo do limite - banco 2',
'P0440':'Sistema de controle de emissoes evaporativas (EVAP)',
'P0441':'Fluxo incorreto de purga do sistema EVAP',
'P0442':'Pequeno vazamento no sistema EVAP',
'P0443':'Circuito da valvula A de purga do sistema EVAP',
'P0444':'Circuito aberto da valvula A de purga do sistema EVAP',
'P0445':'Circuito em curto da valvula A de purga do sistema EVAP',
'P0455':'Vazamento grande no sistema EVAP / sem fluxo',
'P0456':'Vazamento muito pequeno no sistema EVAP',
'P0460':'Circuito A do sensor de nivel de combustivel',
'P0500':'Sensor A de velocidade do veiculo',
'P0505':'Sistema de controle da marcha lenta',
'P0506':'Rotacao da marcha lenta abaixo da esperada',
'P0507':'Rotacao da marcha lenta acima da esperada',
'P0520':'Circuito do sensor/interruptor de pressao do oleo',
'P0521':'Sensor/interruptor de pressao do oleo: faixa/desempenho',
'P0522':'Sensor/interruptor de pressao do oleo: sinal baixo',
'P0523':'Sensor/interruptor de pressao do oleo: sinal alto',
'P0560':'Tensao do sistema',
'P0562':'Tensao do sistema baixa',
'P0563':'Tensao do sistema alta',
'P0600':'Comunicacao serial entre modulos',
'P0601':'Memoria do modulo de controle: verificacao de integridade',
'P0606':'Processador do modulo de controle ECM/PCM',
'P0700':'Sistema de controle da transmissao - solicitacao da MIL',
'P0715':'Circuito A do sensor de velocidade de entrada/turbina',
'P0720':'Circuito do sensor de velocidade de saida da transmissao',
'P0730':'Relacao de marcha incorreta',
'P0740':'Circuito da embreagem do conversor de torque',
'P2002':'Eficiencia do filtro de particulas diesel abaixo do limite - banco 1',
'P2263':'Sistema de sobrealimentacao do turbo/compressor: desempenho',
'P2463':'Filtro de particulas diesel: restricao / acumulo de fuligem',
'P3400':'Sistema de desativacao de cilindros - banco 1',
'U0001':'Barramento CAN de alta velocidade',
'U0100':'Perda de comunicacao com o modulo ECM/PCM A',
'U0101':'Perda de comunicacao com o modulo da transmissao (TCM)',
'U0121':'Perda de comunicacao com o modulo do ABS',
'U0140':'Perda de comunicacao com o modulo da carroceria (BCM)',
'U0155':'Perda de comunicacao com o painel de instrumentos',
}
for n in range(1,13):
 pt[f'P{300+n:04d}']=f'Falha de combustao detectada no cilindro {n}'
 pt[f'P{200+n:04d}']=f'Circuito aberto do injetor do cilindro {n}'
for n in range(12):pt[f'P{351+n:04d}']=f'Circuito primario/secundario da bobina de ignicao {chr(65+n)}'
for n in range(1,13):pt[f'P{670+n:04d}']=f'Circuito da vela aquecedora do cilindro {n}'
for start,bank,sensor in [(130,1,1),(136,1,2),(142,1,3),(150,2,1),(156,2,2),(162,2,3)]:
 for off,term in enumerate(['Circuito da sonda de oxigenio','Sonda de oxigenio: sinal baixo','Sonda de oxigenio: sinal alto','Sonda de oxigenio: resposta lenta','Sonda de oxigenio: sem atividade','Circuito do aquecedor da sonda de oxigenio']):pt[f'P{start+off:04d}']=f'{term} - banco {bank}, sensor {sensor}'
scopes=['GENERIC']+sorted({scope for scope,code in chosen if scope!='GENERIC'})
ids={s:i for i,s in enumerate(scopes)};catalog=zlib.crc32('\n'.join(scopes).encode())
rows=sorted(chosen.values(),key=lambda x:(ids[x['scope']],number(x['code'])))
ptused=0;records=[]
for row in rows:
 translated=pt.get(row['code'],'') if row['scope']=='GENERIC' else ''
 if translated:ptused+=1
 row['pt']=translated;records.append(row)
header_size=80;index_size=16;data_offset=header_size+index_size*len(records);offset=data_offset;index=bytearray();payloads=bytearray()
for row in records:
 c,m=number(row['code']),ids[row['scope']];en=row['en'].encode('ascii');p=row['pt'].encode('ascii');flags=1 if p else 0
 blob=struct.pack('<HHBBHH',c,m,flags,row['source'],len(en),len(p))+en+p
 index+=struct.pack('<HHIHBBI',c,m,offset,len(blob),flags,row['source'],zlib.crc32(blob));payloads+=blob;offset+=len(blob)
footer_at=offset
credits={'attribution':'OBDex (CC0), AutoDiag2 (ODbL/DbCL), Wal33D/Waleed Judah (MIT)','license':'ODbL-1.0 + DbCL-1.0','sources':json.loads((BASE/'ORIGENS.json').read_text(encoding='utf-8')),'sourceOffer':'Source CSV, normalized inputs and builder are included in DRIVE_3_2_0_WIFI_SD_FONTES.zip','licenseTexts':{p.name:p.read_text(encoding='utf-8') for p in sorted((BASE/'licencas').glob('*.txt'))}}
footer=b'\nDRIVE_DTC_CREDITS_V1\n'+json.dumps(credits,ensure_ascii=True,separators=(',',':')).encode('ascii')+b'\n';offset+=len(footer)
header=bytearray(80);struct.pack_into('<8sHHIIHHIIIII',header,0,b'DRVDTC01',1,80,offset,len(records),len(scopes),16,80,data_offset,catalog,20261114,1);struct.pack_into('<I',header,40,footer_at);struct.pack_into('<I',header,76,zlib.crc32(header[:76]))
out=ROOT/'cartao/drive-dtc';out.mkdir(parents=True,exist_ok=True);binary=bytes(header+index+payloads+footer);(out/'library.bin').write_bytes(binary)
with (BASE/'definicoes.csv').open('w',encoding='utf-8',newline='') as f:
 writer=csv.DictWriter(f,fieldnames=['code','scope','en','pt','source']);writer.writeheader();writer.writerows(records)
meta={'format':'drive-dtc-library-v1','version':'2026.11.14.1','definitions':len(records),'generic':sum(x['scope']=='GENERIC' for x in records),'manufacturerAndEcu':sum(x['scope']!='GENERIC' for x in records),'uniqueCodes':len({x['code'] for x in records}),'portugueseReviewed':ptused,'scopeCount':len(scopes),'scopes':scopes,'catalogCRC':catalog,'bytes':len(binary),'sha256':hashlib.sha256(binary).hexdigest(),'discarded':dict(rejected),'conflicts':len(conflicts),'sourcePriority':['OBDex','AutoDiag2','Wal33D'],'license':'ODbL-1.0 + DbCL-1.0; upstream attribution retained','dataLanguage':'Original English; reviewed Portuguese subset; no invented translation'}
(BASE/'MANIFESTO.json').write_text(json.dumps(meta,ensure_ascii=False,indent=2)+'\n',encoding='utf-8');(out/'MANIFESTO.json').write_bytes((BASE/'MANIFESTO.json').read_bytes());(BASE/'CONFLITOS.json').write_text(json.dumps(conflicts,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
headertext='#pragma once\n#include <stdint.h>\nnamespace DtcCatalog {\ninline constexpr uint32_t Signature='+str(catalog)+'U;\ninline constexpr unsigned ScopeCount='+str(len(scopes))+';\ninline constexpr const char*Scopes[]={'+','.join(json.dumps(s) for s in scopes)+'};\n}\n'
for folder in ['firmware/NextionBluetooth','recovery/DriveRecovery']:(ROOT/folder/'DtcCatalog.h').write_text(headertext,encoding='utf-8')
print(json.dumps(meta,ensure_ascii=False,indent=2))
