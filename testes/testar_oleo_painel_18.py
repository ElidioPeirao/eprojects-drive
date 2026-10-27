from pathlib import Path
import subprocess,os,re
r=Path(__file__).resolve().parent.parent;t=r/'testes';s=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
def function(name):
 a=re.search(r'void '+name+r'\([^;{]*\)\s*\{',s).start();return s[a:s.index('\n}\n',a)+3]
prefix=(t/'panel_actual_1_0_15.cpp').read_text(encoding='utf-8').split('void drawDecimal(')[0]
prefix=prefix.replace('unsigned ids[]={0,7,2,1,13,8};','unsigned ids[]={30,7,2,1,13,8};')
prefix=prefix.replace('void indicatorText(unsigned,unsigned,unsigned,unsigned,const String&,uint16_t=65535,uint16_t=UI_CARD){}','String safeText(const String&v,unsigned n){return v.s.substr(0,n);}')
main=r'''
int main(){for(amount=1;amount<=6;++amount){activePage=amount+2;clearCaches();readings[30].value=350;commands.clear();bytes=0;renderPanel();assert(bytes<3000);bool label=false;for(auto&x:commands)if(x.find("PRESS. OLEO")!=std::string::npos)label=true;assert(label);assert(cardValues[0].s=="N:3.50");
 clearCaches();pidAvailable&=~(1UL<<30);commands.clear();renderPanel();assert(cardValues[0].s=="T:SEM PID");pidAvailable=ALL_SIGNAL_MASK;}
 std::cout<<"PASS: seis layouts reais com pressao de oleo em modo teste; nome por fonte existente, unidade bar, numero 3.50 e SEM PID real sem acesso a bitmap inexistente.\n";}
'''
p=t/'oil_panel_actual_1_0_18.cpp';p.write_text(prefix+function('indicatorText')+function('drawDecimal')+function('drawNumber')+function('renderPanel')+main,encoding='utf-8')
env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
run=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
run=subprocess.run([str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert run.returncode==0,run.stderr
(t/'oil_panel_actual_1_0_18.log').write_text(run.stdout,encoding='utf-8');print(run.stdout)
