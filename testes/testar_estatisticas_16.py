from pathlib import Path
import subprocess,os,json,re
r=Path(__file__).resolve().parent.parent;t=r/'testes'
s=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
def function(name):
 a=re.search(r'void '+name+r'\([^;{]*\)\s*\{',s).start();return s[a:s.index('\n}\n',a)+3]
prefix=(t/'panel_actual_1_0_15.cpp').read_text(encoding='utf-8').split('void drawDecimal(')[0]
prefix=prefix.replace('unsigned ids[]={0,7,2,1,13,8};','unsigned ids[]={0,7,2,1,13,8,15,16,3,4,9,28};')
prefix=prefix.replace('void indicatorText(unsigned,unsigned,unsigned,unsigned,const String&,uint16_t=65535,uint16_t=UI_CARD){}\n','')
prefix+='''
#include "../firmware/NextionBluetooth/IndicatorStats.h"
IndicatorStats realIndicators[SIGNAL_COUNT]={},demoIndicators[SIGNAL_COUNT]={};
bool demoActive=false,indicatorOpen=true,indicatorDrawn=false,dirty=true;
unsigned indicatorId=0;
uint32_t indicatorDrawAt=0,indicatorRepairAt=0,indicatorResetUntil=0;
String indicatorShown[4],indicatorResetShown;
IndicatorStats*activeIndicators(){return demoActive?demoIndicators:realIndicators;}
bool panelVisible(){return activePage>=3&&activePage<=8;}
bool dataSession(){return true;}
String safeText(const String&v,unsigned n){return v.s.substr(0,n);}
unsigned returns=0;
void showPanel(){indicatorOpen=false;indicatorDrawn=false;++returns;}
'''
main=r'''
void emit(const char*label,bool reset=false){
 commands.clear();bytes=0;renderIndicator();assert(bytes<2600);
 std::cout<<"FRAME "<<indicatorId<<" "<<label<<" "<<reset<<"\n";
 const auto&def=SIGNALS[indicatorId];const auto&v=activeIndicators()[indicatorId];
 char text[32];signalFormat(indicatorId,readings[indicatorId].value,text,sizeof(text));std::cout<<"EXPECT 0 "<<text<<"\n";
 if(v.count){signalFormat(indicatorId,v.high,text,sizeof(text));std::cout<<"EXPECT 1 "<<text<<"\n";signalFormat(indicatorId,v.low,text,sizeof(text));std::cout<<"EXPECT 2 "<<text<<"\n";}
 else std::cout<<"EXPECT 1 ---\nEXPECT 2 ---\n";
 indicatorMean(&v,def.decimals,text,sizeof(text));std::cout<<"EXPECT 3 "<<text<<"\n";
 for(auto&c:commands)std::cout<<c<<"\n";
}
int main(){
 int32_t base[]={870,0,90,95,38,150,450,90,1420,1200,75,650,300,350,22,-70,10000,10,-20,400,500,700,50,-50,200,6000,6500,100,101,10,350};
 activePage=8;amount=6;
 for(unsigned id=0;id<SIGNAL_COUNT;++id){
  indicatorId=id;indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;indicatorRepairAt=0;
  indicatorSample(&realIndicators[id],base[id],1);indicatorSample(&realIndicators[id],base[id]+1,1);indicatorSample(&realIndicators[id],base[id]+10,1);indicatorSample(&realIndicators[id],999999,0);
  readings[id].value=base[id]+10;
  clockMs+=1500;emit("OPEN",true);
  for(unsigned k=0;k<4;++k){clockMs+=300;emit(k==3?"REPAIR":"UNCHANGED");}
 }
 indicatorId=7;indicatorDrawn=false;clockMs+=1500;emit("OPEN",true);
 IndicatorStats rpm=realIndicators[0];
 indicatorTap(400,250);assert(indicatorResetUntil&&realIndicators[7].count==3);emit("CONFIRM");
 clockMs+=100;indicatorTap(400,250);assert(!indicatorResetUntil&&!realIndicators[7].count);emit("RESET");
 assert(realIndicators[0].sum==rpm.sum&&realIndicators[0].count==rpm.count);
 indicatorSample(&realIndicators[7],90,1);readings[7].value=90;clockMs+=100;emit("NEW_SAMPLE");
 clockMs+=100;indicatorTap(400,250);assert(indicatorResetUntil);clockMs+=4001;
 // Loop real expira a confirmacao; um toque apos a janela apenas arma novamente.
 indicatorTap(400,250);assert(realIndicators[7].count==1);
 indicatorTap(80,250);assert(!indicatorOpen&&returns==1&&obdReading);
 // Segunda pagina: o mesmo slot deve consultar o indice do perfil, nao slot 0..5.
 amount=12;panelPage=1;indicatorTap(280,120);assert(indicatorOpen&&indicatorId==16);
 indicatorTap(80,250);assert(panelPage==1&&returns==2);
 indicatorTap(160,120);assert(!indicatorOpen); // espaco entre os cartoes
 // Demo mantem banco separado, inclusive ao limpar pelo botao real do popup.
 demoActive=true;indicatorId=7;indicatorOpen=true;indicatorDrawn=false;indicatorResetUntil=0;
 indicatorSample(&demoIndicators[7],250,1);readings[7].value=250;clockMs+=1000;emit("DEMO",true);
 indicatorTap(400,250);clockMs+=100;indicatorTap(400,250);assert(!demoIndicators[7].count&&realIndicators[7].count==1);
 assert(obdReading);
}
'''
code=prefix+'\n'+'\n'.join(function(n) for n in ['drawDecimal','indicatorText','indicatorNumber','renderIndicator','indicatorTap'])+'\n'+main
p=t/'indicator_actual_1_0_16.cpp';p.write_text(code,encoding='utf-8')
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env)
assert run.returncode==0,run.stderr
run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env)
assert run.returncode==0,run.stderr
(t/'indicator_commands_1_0_16.log').write_text(run.stdout,encoding='utf-8')
# Verificacao da integracao: uma unica amostra por evento OBD_VALUE; demo usa outro banco.
assert s.count('indicatorSample(&realIndicators[index],(int32_t)e.number,e.valid);')==1
assert s.index('if((demoActive||demoRequested)&&e.type>=OBD_INFO)continue;')<s.index('indicatorSample(&realIndicators[index]')
assert 'for(auto &v:realIndicators)indicatorClear(&v);' in s
assert 'if(panelVisible()&&!indicatorOpen&&direction&&signalCount(selectedSignals)>6)' in s
demo=(r/'firmware/NextionBluetooth/DemoMode.h').read_text(encoding='utf-8')
assert 'indicatorSample(&demoIndicators[i],demo.values[i],1);' in demo
assert 'for(auto &v:demoIndicators)indicatorClear(&v);' in demo
print(json.dumps({'actual_popup_frames':run.stdout.count('FRAME '),'all_signals':31,'reset_single_signal':True,'demo_isolated':True,'second_panel_page':True,'obd_keeps_running':True},indent=2))
