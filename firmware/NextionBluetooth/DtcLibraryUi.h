#pragma once
namespace DtcLibraryUi {
enum Mode{Closed,Home,Brands,Input,Entry};static Mode mode=Closed,afterBrands=Home;static int returnPage=13;static unsigned brandPage=0,inputFamily=0,inputUsed=0,entryPage=0;static uint16_t inputDigits=0,entryCode=0;static bool english=false,fromFault=false;static String painted="",notice="";
bool opened(){return mode!=Closed;}void cancel(){mode=Closed;painted="";}void refresh(){painted="";dirty=true;}
void txt(int x,int y,int w,int h,const String&s,uint16_t color=65535,uint16_t bg=UI_BG,bool center=false){command("xstr "+String(x)+","+String(y)+","+String(w)+","+String(h)+",0,"+String(color)+","+String(bg)+","+String(center?1:0)+",1,1,\""+safeText(s,54)+"\"");}
void box(int x,int y,int w,int h,const String&s,bool primary=false){command("fill "+String(x)+","+String(y)+","+String(w)+","+String(h)+","+String(primary?themeAccent():UI_CARD));txt(x+2,y,w-4,h,s,primary?UI_BG:65535,primary?themeAccent():UI_CARD,true);}
bool hit(int x,int y,int bx,int by,int w,int h){return x>=bx&&x<bx+w&&y>=by&&y<by+h;}
const char*stateLabel(){switch(DtcLibrary::state()){case DtcLibrary::Ready:return "Biblioteca disponivel no cartao";case DtcLibrary::NoCard:return "Falha no acesso ao cartao";case DtcLibrary::NoFile:return "Biblioteca ainda nao instalada";case DtcLibrary::Invalid:return "Arquivo incompativel ou danificado";case DtcLibrary::ReadFailed:return "Leitura da biblioteca indisponivel";default:return "Preparando consulta...";}}
String scopeLabel(unsigned value){return value?String(DtcLibrary::scopeName(value)):String("Padrao SAE / sem marca");}
void open(){returnPage=activePage;mode=Home;fromFault=false;notice="";DtcDb::Result unused;DtcLibrary::lookup(0,false,unused);refresh();}
void openEntry(uint16_t code){returnPage=activePage;entryCode=code;entryPage=0;english=false;fromFault=true;mode=Entry;notice="";refresh();}
void close(){int page=returnPage;cancel();navigate(UI_PAGES[page],page);}
void systemButton(){if(driveShown[6]=="DTCDB")return;command("tsw hFoot1,0");box(164,276,71,40,"Monitor");box(240,276,74,40,"Base DTC");driveShown[6]="DTCDB";}
bool shortcut(int x,int y){if(activePage!=20||!uiAction(&uiSession,uiSession.token)||y<276||y>=316)return false;if(x>=164&&x<235){navigate("monitor",10);return true;}if(x>=240&&x<314){open();return true;}return false;}
unsigned wrapped(const char*text,char lines[12][53]){unsigned count=0;const char*p=text;while(*p&&count<12){while(*p==' ')p++;size_t n=strlen(p);if(n>52){n=52;while(n&&p[n]!=' ')n--;if(!n)n=52;}memcpy(lines[count],p,n);lines[count][n]=0;count++;p+=n;}return count;}
void render(){
 DtcDb::Result result;bool complete=true,internal=false;if(mode==Entry){complete=DtcLibrary::lookup(entryCode,english,result);if(!complete||result.status==DtcDb::Unavailable||result.status==DtcDb::IoError||result.status==DtcDb::Corrupt){String fallback=dtcBuiltinDescription(entryCode);if(!fallback.startsWith("Consulte")){result={};snprintf(result.text,sizeof(result.text),"%s",fallback.c_str());result.status=DtcDb::Found;result.portuguese=true;complete=true;internal=true;}}}
 String key=String((unsigned)mode)+":"+String((unsigned)DtcLibrary::state())+":"+String(DtcLibrary::rows())+":"+String(DtcLibrary::scope())+":"+String(brandPage)+":"+String(inputFamily)+":"+String(inputDigits)+":"+String(inputUsed)+":"+String(entryCode)+":"+String(entryPage)+":"+String(english)+":"+String(internal)+":"+notice+(mode==Entry?String((unsigned)result.status)+result.text:"");
 if(key==painted)return;painted=key;command("tsw 255,0");command("vis 255,0");command("sendxy=1");command("fill 0,0,480,320,"+String(UI_BG));picture(12,8,976+themeIndex());txt(46,3,422,32,mode==Entry?"DETALHES DA BIBLIOTECA":mode==Input?"CONSULTAR CODIGO":mode==Brands?"SELECIONAR MARCA / ECU":"BIBLIOTECA DTC");command("line 12,40,467,40,"+String(UI_LINE));
 if(mode==Home){
  txt(12,49,456,22,stateLabel(),themeAccent());txt(12,77,456,22,String(DtcLibrary::rows())+" definicoes / consulta offline");txt(12,104,456,22,scopeLabel(DtcLibrary::scope()),38066);
  txt(12,133,456,22,notice.length()?notice:"OBDex / AutoDiag2 / Wal33D - ODbL",38066);
  box(12,164,222,40,"Marca / ECU");box(246,164,222,40,"Consultar codigo",true);box(12,212,456,40,"Reler cartao");box(12,270,456,40,"Voltar");
 }else if(mode==Brands){
  txt(12,48,456,22,"OEM depende do ano, motor e modulo.",38066);
  for(unsigned row=0;row<4;row++){unsigned id=brandPage*4+row;if(id>=DtcCatalog::ScopeCount)continue;box(12,79+row*40,456,35,(id==DtcLibrary::scope()?"* ":"  ")+scopeLabel(id),id==DtcLibrary::scope());}
  txt(12,241,456,20,String(brandPage+1)+" / "+String((DtcCatalog::ScopeCount+3)/4),38066);box(12,270,220,40,"Voltar");box(244,270,224,40,"Mais marcas");
 }else if(mode==Input){
  static const char family[]="PCBU",hex[]="0123456789ABCDEF";String code=String(family[inputFamily]);for(unsigned i=0;i<4;i++)code+=i<inputUsed?hex[(inputDigits>>(12-i*4))&15]:'-';txt(12,47,456,27,code,themeAccent(),UI_BG,true);
  for(unsigned i=0;i<4;i++)box(12+i*116,80,108,28,String(family[i]),i==inputFamily);
  for(unsigned i=0;i<16;i++)box(12+(i%4)*116,116+(i/4)*31,108,27,String(hex[i]));
  box(12,270,146,40,"Voltar");box(166,270,146,40,"Apagar");box(320,270,148,40,"Consultar",inputUsed==4);
 }else if(mode==Entry){
  char code[6];dtcFormat(entryCode,code);txt(12,47,456,23,String(code)+" / "+scopeLabel(result.status==DtcDb::Found?result.scope:DtcLibrary::scope()),themeAccent());
  if(!complete)txt(16,97,448,26,"Consultando biblioteca no cartao...");
  else if(result.status==DtcDb::Found){
   char lines[12][53]={};unsigned n=wrapped(result.text,lines),pages=max(1U,(n+5)/6);if(entryPage>=pages)entryPage=0;
   for(unsigned i=0;i<6&&entryPage*6+i<n;i++)txt(16,87+i*23,448,22,lines[entryPage*6+i]);
   static const char*sources[]={"","OBDex","AutoDiag2","Wal33D"};txt(12,226,456,20,internal?String("Base interna / PT; biblioteca externa indisponivel"):String(result.portuguese?"PT revisado / ":"Original EN / ")+sources[result.source],38066);
  }else txt(16,97,448,46,result.status==DtcDb::Unavailable?stateLabel():result.status==DtcDb::NotFound?"Definicao nao encontrada neste contexto.":"Registro danificado ou erro de leitura.");
  txt(12,247,456,18,internal?"Base interna limitada; confira o acesso ao cartao.":"Referencia comunitaria; confirme o veiculo.",38066);box(12,274,108,36,"Voltar");box(128,274,108,36,"PT / EN");box(244,274,108,36,DtcLibrary::state()>=DtcLibrary::NoCard?String("Reler"):String(entryPage+1)+" >");box(360,274,108,36,"Marca/ECU");
 }
}
void tap(int x,int y){
 if(mode==Home){if(hit(x,y,12,164,222,40)){afterBrands=Home;brandPage=DtcLibrary::scope()/4;mode=Brands;}else if(hit(x,y,246,164,222,40)){mode=Input;inputUsed=inputDigits=inputFamily=0;}else if(hit(x,y,12,212,456,40)){DtcLibrary::retry();DtcDb::Result unused;DtcLibrary::lookup(0,false,unused);}else if(hit(x,y,12,270,456,40)){close();return;}}
 else if(mode==Brands){if(y>=79&&y<239&&x>=12&&x<468&&(y-79)%40<35){unsigned row=(y-79)/40,id=brandPage*4+row;if(row<4&&id<DtcCatalog::ScopeCount){if(!DtcLibrary::selectScope(id))notice="Nao foi possivel salvar a selecao.";mode=afterBrands;entryPage=0;}}else if(hit(x,y,12,270,220,40))mode=afterBrands;else if(hit(x,y,244,270,224,40))brandPage=(brandPage+1)%((DtcCatalog::ScopeCount+3)/4);}
 else if(mode==Input){if(y>=80&&y<108&&x>=12&&x<468&&(x-12)%116<108){unsigned col=(x-12)/116;if(col<4)inputFamily=col;}else if(y>=116&&y<240&&x>=12&&x<468&&(x-12)%116<108&&(y-116)%31<27){unsigned value=(y-116)/31*4+(x-12)/116;if(value<16&&inputUsed<4&&(inputUsed||value<4)){inputDigits|=value<<(12-4*inputUsed);inputUsed++;}}else if(hit(x,y,12,270,146,40))mode=Home;else if(hit(x,y,166,270,146,40)){if(inputUsed){inputUsed--;inputDigits&=~(15U<<(12-4*inputUsed));}}else if(hit(x,y,320,270,148,40)&&inputUsed==4){entryCode=(inputFamily<<14)|inputDigits;entryPage=0;english=false;fromFault=false;mode=Entry;}}
 else if(mode==Entry&&y>=274&&y<310){if(x>=12&&x<120){if(fromFault){close();return;}mode=Home;}else if(x>=128&&x<236){english=!english;entryPage=0;}else if(x>=244&&x<352){if(DtcLibrary::state()>=DtcLibrary::NoCard)DtcLibrary::retry();else entryPage=(entryPage+1)%2;}else if(x>=360&&x<468){afterBrands=Entry;brandPage=DtcLibrary::scope()/4;mode=Brands;}}
 refresh();
}
}
