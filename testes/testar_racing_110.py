from pathlib import Path
import subprocess,os,json,sys
r=Path(__file__).resolve().parent.parent;t=r/'testes'
source=(r/'firmware/NextionBluetooth/NextionBluetooth.ino').read_text(encoding='utf-8')
def function(name):
 start=source.index('void '+name+'(');end=source.index('\n}\n',start)+3;return source[start:end]
prefix=(t/'panel_theme_actual_110.cpp').read_text(encoding='utf-8').split('void drawDecimal(')[0]
main=r'''String raceClockShown;
'''+function('drawDecimal')+'\n'+function('raceClock')+r'''
int main(int argc,char**argv){
 testTheme=argc>1?unsigned(argv[1][0]-48):0;
 const char* values[]={"---","0.00","0.01","0.09","0.10","0.99","1.00","1.01","9.99","10.00","99.99","100.00","---","0.00"};
 for(auto v:values){commands.clear();raceClock(v);std::cout<<"FRAME "<<v<<"\n";for(auto c:commands)std::cout<<c<<"\n";}
}
'''
p=t/'race_clock_110.cpp';p.write_text(prefix+main,encoding='utf-8');env=os.environ.copy();env['PATH']=r'C:\msys64\ucrt64\bin;'+env['PATH']
a=subprocess.run([r'C:\msys64\ucrt64\bin\g++.exe','-std=c++17','-O2',str(p),'-o',str(p.with_suffix('.exe'))],capture_output=True,text=True,env=env);assert a.returncode==0,a.stderr
results=[]
for theme in range(4):
 a=subprocess.run([str(p.with_suffix('.exe')),str(theme)],capture_output=True,text=True,env=env);assert a.returncode==0,a.stderr
 (t/f'race_clock_110_tema{theme}.log').write_text(a.stdout,encoding='utf-8')
 a=subprocess.run([sys.executable,str(t/'verificar_clock_110.py'),str(theme)],capture_output=True,text=True);assert a.returncode==0,a.stdout+a.stderr
 results.append(json.loads(a.stdout))
(t/'racing_110.json').write_text(json.dumps(results,indent=2),encoding='utf-8');print(json.dumps(results,indent=2))
