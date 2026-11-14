#pragma once
// Native Nextion 3.0.0 pages and assets; generated IDs from INTERFACE_3_0_0.json.
bool nativeUi=false;NativeState::Cache nativeCache;uint8_t nativePageId=255;
const uint16_t nativeGlyphs[]={1192,1193,1194,1195,1196,1197,1198,1199,1200,1201,1202,1203,1204,1205,1206,1152,1143,1144,1145,1146,1147,1148,1149,1150,1151,1207,1208,1209,1210,1211,1212,1213,1214,1215,1216,1217,1218,1219,1220,1221,1222,1223,1224,1225,1226,1227,1228,1229,1230,1231,1232,1233,1234,1235,1236,1237,1238,1239,1240,1241,1242,1243,1244,1245,1163,1176,1174,1165,1155,1166,1167,1168,1160,1169,1170,1171,1178,1177,1161,1162,1153,1156,1164,1157,1159,1175,1154,1173,1158,1172,1246,1247,1248,1249};
bool nPage(const char*name){if(!nativeCache.enter(name))return false;progressBackShown=-1;const char*pages[]={"wifiInicio","wifiRedes","wifiVersoes","wifiSenha","wifiResumo","wifiProgresso","wifiErro","wifiConcluido"};nativePageId=255;for(unsigned i=0;i<8;i++)if(!strcmp(name,pages[i]))nativePageId=40+i;cmd(String("page ")+name);cmd("tsw 255,0");cmd("sendxy=1");return true;}
void nText(const char*name,String value){String escaped=clean(value.substring(0,64));if(nativeCache.text(name,escaped.c_str()))cmd(String(name)+".txt=\""+escaped+"\"");}
void nPicture(const char*name,uint16_t picture){if(nativeCache.picture(name,picture))cmd(String(name)+".pic="+String(picture));}
void nVisible(const char*name,bool show){if(!nativeCache.visibility(name,show))return;for(const char*prefix:{"b","l","r",""})cmd(String("vis ")+prefix+name+","+(show?"1":"0"));if(show)cmd(String("ref ")+name);}
void nButton(const char*name,const String&label,int w,int h){
 if(label=="Buscar atualizacoes"&&w==456&&h==42){nPicture(name,1125);return;}
 if(label=="Trocar rede"&&w==456&&h==38){nPicture(name,1128);return;}
 if(label=="Voltar ao painel"&&w==456&&h==38){nPicture(name,1129);return;}
 if(label=="Voltar"&&w==220&&h==40){nPicture(name,1134);return;}
 if(label=="Mais redes"&&w==224&&h==40){nPicture(name,1135);return;}
 if(label=="Mais versoes"&&w==224&&h==40){nPicture(name,1138);return;}
 if(label=="Mostrar"&&w==96&&h==34){nPicture(name,1142);return;}
 if(label=="ABC"&&w==62&&h==29){nPicture(name,1181);return;}
 if(label=="Apagar"&&w==63&&h==29){nPicture(name,1182);return;}
 if(label=="123 #+"&&w==76&&h==29){nPicture(name,1183);return;}
 if(label=="Espaco"&&w==235&&h==29){nPicture(name,1184);return;}
 if(label=="Limpar"&&w==133&&h==29){nPicture(name,1185);return;}
 if(label=="Cancelar"&&w==146&&h==32){nPicture(name,1188);return;}
 if(label=="Conectar"&&w==304&&h==32){nPicture(name,1191);return;}
 if(label=="Atualizar agora"&&w==224&&h==40){nPicture(name,1255);return;}
 if(label=="Trocar rede"&&w==456&&h==40){nPicture(name,1258);return;}
 if(label=="Trocar rede"&&w==456&&h==36){nPicture(name,1263);return;}
 if(label=="Tentar novamente"&&w==220&&h==40){nPicture(name,1264);return;}
 if(label=="Voltar ao painel"&&w==224&&h==40){nPicture(name,1265);return;}
 if(label=="Confirmar e reiniciar"&&w==456&&h==40){nPicture(name,1267);return;}
 if(label=="Buscar novamente"&&w==224&&h==40){nPicture(name,1268);return;}
 if(label=="Voltar ao painel"&&w==456&&h==40){nPicture(name,1269);return;}
 if(label=="Ocultar"&&w==96&&h==34){nPicture(name,1270);return;}
 if(label=="abc"&&w==62&&h==29){nPicture(name,1271);return;}
 if(label=="#+="&&w==62&&h==29){nPicture(name,1272);return;}
 if(label=="Mais #+"&&w==76&&h==29){nPicture(name,1273);return;}
 if(label=="ABC"&&w==76&&h==29){nPicture(name,1274);return;}
}
void nHome(){screen=Home;nPage("wifiInicio");nText("tMsg",homeStatus.length()?homeStatus:(settings.getString("token","").length()?"Busque a atualizacao mais recente.":"Servico indisponivel. Contate o suporte."));}
void nNetworks(){screen=Networks;nPage("wifiRedes");for(int row=0;row<4;row++){int i=listOffset+row;nText((String("tRow")+row).c_str(),i<networks?cachedWifi[i].ssid+"   "+String(cachedWifi[i].rssi)+" dBm":String(""));}cmd(String("vis tEmpty,")+(networks<=0?"1":"0"));if(networks<=0){nText("tEmpty",scanRequested?"Buscando redes...":"Nenhuma rede encontrada.");}nButton("pNext",networks>0?"Mais redes":"Buscar novamente",224,40);}
void nVersions(){screen=Versions;nPage("wifiVersoes");for(int row=0;row<4;row++){int i=listOffset+row;nText((String("tRow")+row).c_str(),i<releaseCount?releases[i].tag+(SdExperience::same(releases[i].tag.c_str(),settings.getString("fwVersion","").c_str())?"   Atual":""):String(""));}cmd(String("vis tEmpty,")+(releaseCount?"0":"1"));if(!releaseCount){nText("tEmpty","Nenhuma atualizacao disponivel.");}nButton("pNext",releaseCount>4?"Mais versoes":"Buscar novamente",224,40);}
void nInput(){String shown;if(passwordVisible)shown=input;else for(unsigned i=0;i<input.length();i++)shown+='*';if(shown.length()>27)shown=shown.substring(shown.length()-27);nText("tPassword",shown);nText("tCount",String(input.length())+"/63");nButton("pShow",passwordVisible?"Ocultar":"Mostrar",96,34);}
void nKeys(){for(unsigned i=0;i<RecoveryLayout::Keys;i++){char c=RecoveryLayout::character(keyPage,i);if(c>=33&&c<=126)nPicture(("pK"+String(i)).c_str(),nativeGlyphs[c-33]);}nButton("pShift",keyPage<2?(keyPage==1?"abc":"ABC"):"#+=",62,29);nButton("pSymbol",keyPage<2?"123 #+":keyPage==2?"Mais #+":"ABC",76,29);}
void nKeyboard(){screen=Keyboard;pressedKey=-1;nPage("wifiSenha");nText("tSsid",chosenSsid);nInput();nKeys();}
void nSummary(){screen=Summary;nPage("wifiResumo");nText("tVersion","Versao "+job.version);nText("tParts",libraryOnly?"Biblioteca de diagnostico":(plan.firmware||plan.maintenance)&&plan.hmi?"Sistema + Tela":(plan.firmware||plan.maintenance)?"Somente o sistema":"Somente a tela");nText("tTime",durationText(timing.total));}
void nError(String message){screen=Error;nPage("wifiErro");nText("tMsg",userMessage(message));uint8_t p=settings.getUChar("phase",0);nVisible("pChange",p==0||p==5||(libraryUpdating&&p==4));nVisible("pBack",SdPolicy::canExit((SdPolicy::Phase)p));}
void nDone(bool already){screen=Done;nPage("wifiConcluido");nText("tMsg",already?"Tudo atualizado":"Pronto para continuar");nText("tDetails",already?"Sistema e tela ja estao na versao escolhida.":"Atualizacao concluida. Confirme para reiniciar.");if(already)nButton("pBack","Voltar ao painel",456,40);}
void nProgress(String message,uint32_t got,uint32_t total){uint32_t now=millis();if(got&&now-lastProgress<350&&got<total)return;lastProgress=now;bool redraw=screen!=Progress||progressMessage!=message;screen=Progress;if(redraw){progressMessage=message;nPage("wifiProgresso");nText("tMsg",message);nVisible("pChange",false);nText("tEta",timing.total?"Estimativa: "+durationText(timing.total):String(""));if(!total){nText("tPct","");cmd("fill 20,185,440,8,"+String(BORDER));}}progressBack();if(total){unsigned pct=min(100U,(unsigned)((uint64_t)got*100/total));nText("tPct",String(pct)+"%");cmd("fill 20,185,440,8,"+String(BORDER));if(pct)cmd("fill 20,185,"+String(440*pct/100)+",8,"+String(ORANGE));}}
