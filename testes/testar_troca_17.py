from pathlib import Path
import re,os,subprocess,json
r=Path(__file__).resolve().parent.parent;t=r/'testes';s=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
def function(name):
 a=re.search(r'void '+name+r'\([^;{]*\)\s*\{',s).start();return s[a:s.index('\n}\n',a)+3]
prefix=(t/'panel_actual_1_0_15.cpp').read_text(encoding='utf-8').split('void drawDecimal(')[0]
prefix=re.sub(r'^static const char \*SHORT_LABELS.*$', '',prefix,flags=re.M)
prefix='#include "../firmware/NextionBluetooth/CardReplacement.h"\n#include "../firmware/NextionBluetooth/HmiGesture.h"\n#include "../firmware/NextionBluetooth/IndicatorStats.h"\n'+prefix
prefix=prefix.replace('struct Experience{bool compact=false;unsigned accent=0;}experience;','PanelExperience experience;')
prefix=prefix.replace('Experience&currentExperience(){return experience;}uint16_t experienceAccent(unsigned){return UI_ACCENT;}','PanelExperience&currentExperience(){return experience;}')
prefix=re.sub(r'unsigned selectedList\(unsigned\*out\)\{[^\n]+\}', 'uint32_t selectedSignals=DEFAULT_SIGNAL_MASK;\nunsigned selectedList(unsigned*out){return experienceList(&experience,selectedSignals,out);}',prefix)
prefix=prefix.replace('unsigned length()const', 'String&operator+=(const String&o){s+=o.s;return *this;}\n unsigned length()const')
defs='\n'.join(re.findall(r'^static const (?:unsigned SELECT_ORDER|char \*SHORT_LABELS).*$',s,re.M))
extra=r'''
bool session=true,indicatorOpen=false,dirty=true,replacementMode=false,replacementHeading=false,replacementAwaitPress=false,profilesDirty=false;
bool panelVisible(){return activePage>=3&&activePage<=8;}bool dataSession(){return session;}
unsigned replacementOld=0,replacementChoice=0,selectorPage=0;uint32_t replacementMask=0,selectionSaveAt=0;
int replacementProfile=-1,activeProfile=0,selectionReturnPage=0;
HmiGesture touchGesture={};ProfileStore profileStore={};
String optionLabels[8],optionInfo[8];int optionChecks[8]={-1,-1,-1,-1,-1,-1,-1,-1};
unsigned persisted=0,experienceSaves=0,returns=0;uint32_t savedMask=0;PanelExperience savedExperience={};
struct ObdMock{uint32_t mask=0;void setSelection(uint32_t m){mask=m;}}obd;
String safeText(const String&v,unsigned n){return v.s.substr(0,n);}
void saveExperience(){savedExperience=experience;++experienceSaves;}
void persistSelection(){savedMask=selectedSignals;selectionSaveAt=0;profilesDirty=false;profilesSeal(&profileStore);++persisted;}
void navigate(const String&,int page){activePage=page;touchGesture={};replacementHeading=false;for(auto&v:optionLabels)v="\x01";for(auto&v:optionChecks)v=-1;if(page!=9)replacementMode=false;}
void showPanel(){++returns;unsigned ids[SIGNAL_COUNT],n=selectedList(ids);navigate("",session?2+std::min(6U,n-panelPage*6):0);}
bool has(const std::string&v){return std::find(commands.begin(),commands.end(),v)!=commands.end();}
'''
a=s.index(' if(line=="SENS:APPLY"&&replacementMode){')+len(' if(line=="SENS:APPLY"&&replacementMode){')
b=s.index('\n }\n if(line=="SENS:APPLY"){',a)
apply='void applyReplacement(){'+s[a:b]+'\n}\n'
main=r'''
void setup(unsigned n=12){
 experienceDefaults(&experience);profilesInit(&profileStore);selectedSignals=(1UL<<n)-1;assert(profileSave(&profileStore,0,"DIARIO",selectedSignals));
 activeProfile=0;session=true;indicatorOpen=false;replacementMode=false;panelPage=n>6?1:0;activePage=2+std::min(6U,n-panelPage*6);selectionSaveAt=0;persisted=experienceSaves=returns=0;pidKnown=pidAvailable=ALL_SIGNAL_MASK;
}
int main(){
 unsigned checked=0;
 for(unsigned connected=0;connected<2;++connected)for(unsigned mode=0;mode<2;++mode)for(unsigned caps=0;caps<3;++caps)for(selectorPage=0;selectorPage<4;++selectorPage){
  setup();session=connected;replacementMode=mode;replacementOld=6;replacementChoice=15;activePage=9;
  pidKnown=caps?ALL_SIGNAL_MASK:0;pidAvailable=caps==2?ALL_SIGNAL_MASK:0;
  for(auto&v:optionLabels)v="\x01";for(auto&v:optionChecks)v=-1;replacementHeading=false;commands.clear();bytes=0;renderSelection();assert(bytes<2600);
  for(unsigned row=0;row<8;++row){
   unsigned at=selectorPage*8+row,id=at<SIGNAL_COUNT?SELECT_ORDER[at]:SIGNAL_COUNT;
   bool used=id<SIGNAL_COUNT&&(selectedSignals&(1UL<<id));
   bool enabled=id<SIGNAL_COUNT&&(mode?(connected&&(id==6||(!used&&caps==2))):(!connected||used||caps==2));
   assert(has("tsw hOpt"+std::to_string(row)+","+(enabled?"1":"0")));
   if(id<SIGNAL_COUNT&&((connected&&caps!=2)||(mode&&used&&id!=6)))assert(has("tOpt"+std::to_string(row)+".pco=25388"));
   ++checked;
  }
 }
 setup();unsigned oldMask=selectedSignals;openReplacement(40,110);assert(replacementMode&&replacementOld==6&&activePage==9&&replacementAwaitPress&&replacementChoice==6);
 replacementChoice=15;assert(selectedSignals==oldMask&&profileStore.slots[0].mask==oldMask&&!persisted&&!experienceSaves);
 replacementAwaitPress=false;applyReplacement();assert(!replacementMode&&activePage==8&&panelPage==1&&persisted==1&&experienceSaves==1);
 assert(savedMask==((oldMask&~(1UL<<6))|(1UL<<15))&&obd.mask==savedMask&&profileStore.slots[0].mask==savedMask&&profilesValid(&profileStore));
 unsigned ids[SIGNAL_COUNT];assert(selectedList(ids)==12&&ids[6]==15&&ids[5]==5&&ids[7]==7);assert(savedExperience.order[6]==15);
 setup();oldMask=selectedSignals;openReplacement(40,110);replacementChoice=15;showPanel();assert(selectedSignals==oldMask&&!persisted&&!experienceSaves);
 setup();openReplacement(40,110);replacementChoice=15;pidAvailable&=~(1UL<<15);applyReplacement();assert(replacementMode&&!persisted&&selectedSignals==replacementMask);
 setup();openReplacement(40,110);replacementChoice=15;activeProfile=-1;applyReplacement();assert(!replacementMode&&!persisted);
 setup();openReplacement(40,110);replacementChoice=15;session=false;applyReplacement();assert(!replacementMode&&activePage==0&&!persisted);
 setup(1);openReplacement(30,100);assert(replacementOld==0);applyReplacement();assert(!persisted&&!experienceSaves&&selectedSignals==1&&activePage==3);
 std::cout<<"PASS: "<<checked<<" linhas reais do seletor; aplicar/cancelar, perfil, ordem, pagina 2 e suporte revalidado.\n";
}
'''
p=t/'replacement_actual_1_0_17.cpp';p.write_text(prefix+'\n'+defs+'\n'+extra+'\n'+function('renderSelection')+'\n'+function('openReplacement')+'\n'+apply+'\n'+main,encoding='utf-8')
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
(t/'replacement_actual_1_0_17.log').write_text(run.stdout,encoding='utf-8')
assert 'if(replacementMode&&page==9)wire("sendxy=1");' in s
assert s.index('if(replacementMode&&replacementAwaitPress)return;')<s.index('if(line=="SENS:APPLY"&&replacementMode)')
assert 'gesturePressPacket(&touchGesture))replacementAwaitPress=false;' in s
assert 'if(panelVisible()&&!indicatorOpen&&uiAction(&uiSession,uiSession.token)&&gestureHold(' in s
result={'selection_rows_actual':384,'apply_cancel_persist_actual':True,'position_preserved_second_page':True,'availability_rechecked_on_apply':True,'fresh_press_guard_integrated':True,'result':'PASS'}
(t/'troca_1_0_17.json').write_text(json.dumps(result,indent=2),encoding='utf-8');print(run.stdout);print(json.dumps(result,indent=2))
