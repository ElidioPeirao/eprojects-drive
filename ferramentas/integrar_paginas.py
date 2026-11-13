from pathlib import Path
import json
r=Path(r'D:\EPROJECTS_Bluetooth_ESP32\EPROJECTS_DRIVE_3_0_2_DESENVOLVIMENTO');m=json.loads((r/'ihm/INTERFACE_3_0_0.json').read_text(encoding='utf-8'))
lines=['#pragma once','// Native Nextion 3.0.0 pages and assets; generated IDs from INTERFACE_3_0_0.json.','bool nativeUi=false;']
lines += ['const uint16_t nativeGlyphs[]={'+','.join(str(m['glyphs'][str(i)]) for i in range(33,127))+'};']
lines += ['void nPage(const char*name){cmd(String("page ")+name);cmd("tsw 255,0");cmd("sendxy=1");}', 'void nText(const char*name,String value){cmd(String(name)+".txt=\\\""+clean(value)+"\\\"");}']
# use direct raw definitions below to avoid escaping ambiguity
lines[-1]='void nText(const char*name,String value){cmd(String(name)+".txt=\\\""+clean(value)+"\\\"");}'
lines[-1]=r'void nText(const char*name,String value){cmd(String(name)+".txt=\""+clean(value)+"\"");}'
lines += [r'void nVisible(const char*name,bool show){for(const char*prefix:{"","b","l","r"})cmd(String("vis ")+prefix+name+","+(show?"1":"0"));}', 'void nButton(const char*name,const String&label,int w,int h){']
for k,v in m['buttons'].items():
 label,w,hh=k.split('|');lines.append(f' if(label=="{label}"&&w=={w}&&h=={hh}){{cmd(String(name)+".pic={v}");return;}}')
lines += ['}',r'''void nHome(){screen=Home;nPage("wifiInicio");nText("tMsg",settings.getString("token","").length()?"Escolha a versao para continuar.":"Servico indisponivel. Contate o suporte.");}
void nNetworks(){screen=Networks;nPage("wifiRedes");for(int row=0;row<4;row++){int i=listOffset+row;if(i<networks)nText((String("tRow")+row).c_str(),WiFi.SSID(i)+"   "+String(WiFi.RSSI(i))+" dBm");}if(networks<=0)nText("tEmpty","Nenhuma rede encontrada.");nButton("pNext",networks>0?"Mais redes":"Buscar novamente",224,40);}
void nVersions(){screen=Versions;nPage("wifiVersoes");for(int row=0;row<4;row++){int i=listOffset+row;if(i<releaseCount)nText((String("tRow")+row).c_str(),releases[i].tag+(SdExperience::same(releases[i].tag.c_str(),settings.getString("fwVersion","").c_str())?"   Atual":""));}if(!releaseCount)nText("tEmpty","Nenhuma atualizacao disponivel.");nButton("pNext",releaseCount>4?"Mais versoes":"Buscar novamente",224,40);}
void nInput(){String shown;if(passwordVisible)shown=input;else for(unsigned i=0;i<input.length();i++)shown+='*';if(shown.length()>27)shown=shown.substring(shown.length()-27);nText("tPassword",shown);nText("tCount",String(input.length())+"/63");nButton("pShow",passwordVisible?"Ocultar":"Mostrar",96,34);}
void nKeys(){for(unsigned i=0;i<RecoveryLayout::Keys;i++){char c=RecoveryLayout::character(keyPage,i);if(c>=33&&c<=126)cmd("pK"+String(i)+".pic="+String(nativeGlyphs[c-33]));}nButton("pShift",keyPage<2?(keyPage==1?"abc":"ABC"):"#+=",62,29);nButton("pSymbol",keyPage<2?"123 #+":keyPage==2?"Mais #+":"ABC",76,29);}
void nKeyboard(){screen=Keyboard;pressedKey=-1;nPage("wifiSenha");nText("tSsid",chosenSsid);nInput();nKeys();}
void nSummary(){screen=Summary;nPage("wifiResumo");nText("tVersion","Versao "+job.version);nText("tParts",plan.firmware&&plan.hmi?"Sistema + Tela":plan.firmware?"Somente o sistema":"Somente a tela");nText("tTime",durationText(timing.total));}
void nError(String message){screen=Error;nPage("wifiErro");nText("tMsg",userMessage(message));uint8_t p=settings.getUChar("phase",0);nVisible("pChange",p==0||p==5);nVisible("pBack",SdPolicy::canExit((SdPolicy::Phase)p));}
void nDone(bool already){screen=Done;nPage("wifiConcluido");nText("tMsg",already?"Tudo atualizado":"Pronto para continuar");nText("tDetails",already?"Sistema e tela ja estao na versao escolhida.":"Atualizacao concluida. Confirme para reiniciar.");if(already)nButton("pBack","Voltar ao painel",456,40);}
void nProgress(String message,uint32_t got,uint32_t total){uint32_t now=millis();if(got&&now-lastProgress<350&&got<total)return;lastProgress=now;bool redraw=screen!=Progress||progressMessage!=message;screen=Progress;if(redraw){progressMessage=message;nPage("wifiProgresso");nText("tMsg",message);nVisible("pChange",false);if(timing.total)nText("tEta","Estimativa: "+durationText(timing.total));}if(total){unsigned pct=min(100U,(unsigned)((uint64_t)got*100/total));nText("tPct",String(pct)+"%");cmd("fill 20,185,440,8,"+String(BORDER));if(pct)cmd("fill 20,185,"+String(440*pct/100)+",8,"+String(ORANGE));}}
''']
(r/'recovery/DriveRecovery/NativeUi.h').write_text('\n'.join(lines),encoding='utf-8')
p=r/'recovery/DriveRecovery/DriveRecovery.ino';s=p.read_text(encoding='utf-8').replace('DRIVE-Recovery/3.0.1','DRIVE-Recovery/3.0.2')
# forward declarations for functions referenced by NativeUi.h
mark='void showError(String message)'
s=s.replace(mark,'#include "NativeUi.h"\n\n'+mark,1)
s=s.replace('failure=message;Serial.println("OTA ERRO: "+message);screen=Error;', 'failure=message;Serial.println("OTA ERRO: "+message);if(nativeUi){nError(message);return;}screen=Error;')
for signature,call in [('void home(){','nHome()'),('void networksPage(){','nNetworks()'),('void versions(){','nVersions()'),('void keyboard(){','nKeyboard()'),('void keyboardInput(){','nInput()'),('void keyboardKeys(){','nKeys()'),('void summary(){','nSummary()'),('void completed(bool already=false){','nDone(already)')]:s=s.replace(signature,signature+'if(nativeUi){'+call+';return;}',1)
s=s.replace('void progress(String message,uint32_t got=0,uint32_t total=0){','void progress(String message,uint32_t got=0,uint32_t total=0){\n if(nativeUi){nProgress(message,got,total);return;}',1)
s=s.replace('void paintKey(unsigned n,bool active=false){','void paintKey(unsigned n,bool active=false){if(nativeUi)return;',1)
s=s.replace('void button(int x,int y,int w,int h,String text){','void button(int x,int y,int w,int h,String text){if(nativeUi&&screen==Progress&&text=="Trocar rede"){nVisible("pChange",true);return;}',1)
# Global flag must be visible to the earlier button() function.
s=s.replace('void cmd(const String&s)', 'extern bool nativeUi;\nvoid nVisible(const char*,bool);\nvoid cmd(const String&s)',1)
needle='uint32_t theme=0;if(displayValue("theme",theme)'
s=s.replace(needle,'uint32_t observedUi=0,observedSig=0;nativeUi=displayValue("ui",observedUi)&&displayValue("uisig",observedSig)&&observedUi==3000&&observedSig==142362082;\n uint32_t theme=0;if(displayValue("theme",theme)',1)
s=s.replace('if(settings.putString("hmiSha",job.hmi.hash)', 'nativeUi=version==3000&&signature==142362082;if(settings.putString("hmiSha",job.hmi.hash)',1)
p.write_text(s,encoding='utf-8')
p=r/'firmware/NextionBluetooth/PanelUi.h';p.write_text(p.read_text(encoding='utf-8').replace('142362081UL','142362082UL'),encoding='utf-8')
p=r/'firmware/NextionBluetooth/NextionBluetooth.ino';s=p.read_text(encoding='utf-8').replace('line=="HMI:2100:"+String(UI_SIGNATURE)','line=="HMI:3000:"+String(UI_SIGNATURE)||line=="HMI:2100:142362081"');p.write_text(s,encoding='utf-8')
print('Native page integration and 3.0.0 identity prepared')
