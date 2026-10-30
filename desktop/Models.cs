using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Globalization;
using System.Runtime.CompilerServices;
using System.Text.Json;

namespace DriveStudio;
public class Notify : INotifyPropertyChanged {
 public event PropertyChangedEventHandler? PropertyChanged;
 protected void Changed([CallerMemberName] string? name=null)=>PropertyChanged?.Invoke(this,new(name));
 protected bool Set<T>(ref T field,T value,[CallerMemberName]string? name=null){if(EqualityComparer<T>.Default.Equals(field,value))return false;field=value;Changed(name);return true;}
}
public record PlotPoint(double Time,double Value);
public class SignalVm : Notify {
 public int Id{get;init;} public string Name{get;set;}="";public string Unit{get;set;}="";public int Decimals{get;set;}
 public long? Raw{get;private set;}public uint SampleAt{get;private set;}public double? Value=>Raw.HasValue?Raw.Value/Math.Pow(10,Decimals):null;
 public bool Known,Supported,Selected;public long Count{get;private set;}public double Min{get;private set;}public double Max{get;private set;}public double Mean{get;private set;}public List<PlotPoint> Points{get;}=[];
 public string Display=>Value is double v?v.ToString("F"+Decimals,Pt):"—";
 public string Minimum=>Count>0?Min.ToString("F"+Decimals,Pt):"—";public string Maximum=>Count>0?Max.ToString("F"+Decimals,Pt):"—";public string Average=>Count>0?Mean.ToString("F"+Math.Max(1,Decimals),Pt):"—";
 public string State=>Known&&!Supported?"Indisponível no veículo":Raw.HasValue?"Recebendo":!Selected?"Fora da seleção da IHM":"Aguardando amostra";
 public string NiceUnit=>Unit=="C"?"°C":Unit;
 public void SetMeta(string name,string unit,int decimals){Name=name;Unit=unit;Decimals=Math.Clamp(decimals,0,6);Refresh();}
 public void Reset(){Raw=null;SampleAt=0;Count=0;Min=Max=Mean=0;Points.Clear();Refresh();}
 public void ClearStats(){Count=0;Min=Max=Mean=0;Points.Clear();Refresh();}
 public void Sample(long? raw,uint at,double time){bool fresh=raw.HasValue&&(at!=SampleAt||raw!=Raw||Count==0);Raw=raw;SampleAt=at;
  if(fresh&&Value is double v){if(Count==0)Min=Max=Mean=v;else{Min=Math.Min(Min,v);Max=Math.Max(Max,v);Mean+=(v-Mean)/(Count+1);}++Count;Points.Add(new(time,v));}
  else if(!raw.HasValue&&Points.Count>0&&!double.IsNaN(Points[^1].Value))Points.Add(new(time,double.NaN));
  if(Points.Count>6000)Points.RemoveRange(0,Points.Count-6000);while(Points.Count>1&&time-Points[0].Time>180)Points.RemoveAt(0);Refresh();}
 public void Invalidate(){Raw=null;if(Points.Count>0&&!double.IsNaN(Points[^1].Value))Points.Add(new(Points[^1].Time+.001,double.NaN));Refresh();}
 public void Refresh(){foreach(var n in new[]{nameof(Name),nameof(Unit),nameof(NiceUnit),nameof(Display),nameof(Minimum),nameof(Maximum),nameof(Average),nameof(State),nameof(Count)})Changed(n);}
 public static readonly CultureInfo Pt=CultureInfo.GetCultureInfo("pt-BR");
}
public class RaceRow : Notify {
 public string Name{get;init;}="";public uint LastMs,BestMs,Trap10,Runs;public string Last=>LastMs==0?"—":(LastMs/1000d).ToString("F2",SignalVm.Pt)+" s";public string Best=>BestMs==0?"—":(BestMs/1000d).ToString("F2",SignalVm.Pt)+" s";public string Trap=>Trap10==0?"—":(Trap10/10d).ToString("F1",SignalVm.Pt)+" km/h";public string Attempts=>Runs.ToString();public void Refresh(){Changed(nameof(Last));Changed(nameof(Best));Changed(nameof(Trap));Changed(nameof(Attempts));}
}
public record FaultRow(string Code,string Category,string Ecu,string Description);
public class DeviceClock {
 bool started;uint last;long expanded;
 public double Push(uint now){if(!started){started=true;last=now;expanded=now;}else{long delta=unchecked((int)(now-last));if(delta>=0){expanded+=delta;last=now;}else if(-delta>2000){expanded=now;last=now;}}return expanded/1000d;}
 public double At(uint now,uint at)=>Push(now)-unchecked(now-at)/1000d;public void Reset(){started=false;last=0;expanded=0;}
}
public static class Wire {
 public const string Prefix="@DRIVE ";
 public static JsonDocument? Parse(string line){if(line.Length>16384)return null;int at=line.IndexOf(Prefix,StringComparison.Ordinal);if(at<0)return null;try{var d=JsonDocument.Parse(line[(at+Prefix.Length)..],new JsonDocumentOptions{MaxDepth=16});if(d.RootElement.ValueKind!=JsonValueKind.Object||!d.RootElement.TryGetProperty("type",out var type)||type.ValueKind!=JsonValueKind.String){d.Dispose();return null;}return d;}catch(JsonException){return null;}}
 public static string Text(JsonElement e,string name,string fallback="")=>e.TryGetProperty(name,out var p)&&p.ValueKind==JsonValueKind.String?p.GetString()??fallback:fallback;
 public static long Number(JsonElement e,string name,long fallback=0)=>e.TryGetProperty(name,out var p)&&p.ValueKind==JsonValueKind.Number&&p.TryGetInt64(out long n)?n:fallback;
 public static uint UInt(JsonElement e,string name)=>unchecked((uint)Number(e,name));
 public static string Dtc(ushort n)=>"PCBU"[(n>>14)&3]+((n>>12)&3).ToString()+((n>>8)&15).ToString("X")+((n>>4)&15).ToString("X")+(n&15).ToString("X");
}
public class DeviceModel : Notify {
 public ObservableCollection<SignalVm> Signals{get;}=[];public ObservableCollection<RaceRow> Races{get;}=[];public ObservableCollection<FaultRow> Faults{get;}=[];
 public event Action<string>? NewLog;public DeviceClock Clock{get;}=new();public bool HelloReceived,Link,Reading,Simulated,Demo,Replay;public string Firmware="—",Ui="—",Peer="Aguardando aparelho",Profile="—",Message="Conecte o DRIVE pelo cabo USB",DtcMessage="Clique em Consultar / atualizar para ler as falhas.";public uint Now,LastSequence;public double Time;public long Rtt,Queries,Errors,SampleLost,LogLost,FrameLost;public int Protocol,Page,ShiftRpm=6000;public bool RaceReady,RaceRunning,RaceEnabled,RaceValid;public uint RaceLaunch;public int Mil=-1;public long LastPacketTicks;
 long pendingRevision=-1;List<FaultRow> pendingFaults=[];string pendingMessage="";int pendingMil=-1;
 public DeviceModel(){string[] names={"Rotação","Velocidade","Temperatura do motor","Temperatura do óleo","Temperatura de admissão","Borboleta","Carga do motor","MAP absoluto","Tensão da ECU","Fluxo MAF","Avanço de ignição","Combustível","Tempo de motor","Pressão de combustível","Temperatura externa","Turbo relativo","Pressão do rail","Correção curta B1","Correção longa B1","Borboleta B","Pedal D","Pedal E","EGR comandada","Erro EGR","Purga EVAP","Catalisador B1","Catalisador B2","Consumo horário","Pressão atmosférica","Distância com MIL","Pressão de óleo"};string[] units={"rpm","km/h","C","C","C","%","%","bar abs","V","g/s","graus","%","s","bar","C","bar","bar","%","%","%","%","%","%","%","%","C","C","L/h","bar abs","km","bar"};int[] decimals={0,0,0,0,0,1,1,2,2,2,1,1,0,2,0,2,1,1,1,1,1,1,1,1,1,1,1,2,2,0,2};for(int i=0;i<31;++i)Signals.Add(new(){Id=i,Name=names[i],Unit=units[i],Decimals=decimals[i]});foreach(var n in new[]{"0–60 km/h","0–100 km/h","100–200 km/h","1/8 de milha","1/4 de milha"})Races.Add(new(){Name=n});}
 public string Source=>Replay?(Simulated?"REPRODUÇÃO / TESTE":"REPRODUÇÃO"):Demo?"DEMONSTRAÇÃO PC":Simulated?"MODO TESTE NA IHM":"DADOS DO VEÍCULO";
 public string ObdState=>Demo?"Conexão simulada":Replay?"Arquivo local":!Link?"OBD desconectado":Reading?"OBD em leitura":"OBD conectado / leitura pausada";
 public void Reset(bool demo=false,bool replay=false){foreach(var s in Signals)s.Reset();foreach(var v in Races){v.LastMs=v.BestMs=v.Trap10=v.Runs=0;v.Refresh();}Faults.Clear();pendingFaults.Clear();pendingRevision=-1;HelloReceived=Link=Reading=Simulated=false;Demo=demo;Replay=replay;Firmware=Ui="—";Peer="Aguardando aparelho";Profile="—";Message="Aguardando comunicação";DtcMessage="Ainda não consultado na IHM.";Mil=-1;Now=LastSequence=0;Rtt=Queries=Errors=SampleLost=LogLost=FrameLost=0;RaceReady=RaceRunning=RaceEnabled=RaceValid=false;Clock.Reset();Time=0;Touch();}
 void SourceChanged(bool value){if(Simulated!=value){Simulated=value;foreach(var s in Signals)s.Reset();}}
 public void Apply(JsonElement e){string type=Wire.Text(e,"type");uint sequence=Wire.UInt(e,"s");if(type=="hello"){if(Wire.Number(e,"proto")!=1){Message="Protocolo não suportado";Touch();return;}foreach(var s in Signals)s.Reset();Faults.Clear();pendingRevision=-1;Link=Reading=Simulated=false;Clock.Reset();HelloReceived=true;Firmware=Wire.Text(e,"fw");Ui=Wire.Text(e,"uiObserved");if(string.IsNullOrEmpty(Ui))Ui=Wire.Text(e,"ui");LastSequence=0;}
  if(!HelloReceived)return;if(sequence>LastSequence+1&&LastSequence>0)FrameLost+=sequence-LastSequence-1;if(sequence>0)LastSequence=sequence;Now=Wire.UInt(e,"t");Time=Clock.Push(Now);LastPacketTicks=Environment.TickCount64;
  switch(type){
   case "offline":Invalidate();NewLog?.Invoke("[USB] "+Wire.Text(e,"reason","Conexão encerrada"));break;
   case "meta":{int id=(int)Wire.Number(e,"id",-1);if(id>=0&&id<31)Signals[id].SetMeta(Wire.Text(e,"name",Signals[id].Name),Wire.Text(e,"unit",Signals[id].Unit),(int)Wire.Number(e,"d"));break;}
   case "status":{SourceChanged(Wire.Number(e,"sim")!=0);Link=Wire.Number(e,"link")!=0;Reading=Wire.Number(e,"reading")!=0;Peer=Wire.Text(e,"peer");Profile=Wire.Text(e,"profile");Message=Wire.Text(e,"message");Rtt=Wire.Number(e,"rtt");Queries=Wire.Number(e,"queries");Errors=Wire.Number(e,"errors");Protocol=(int)Wire.Number(e,"protocol");Page=(int)Wire.Number(e,"page");ShiftRpm=(int)Math.Clamp(Wire.Number(e,"shift",6000),1000,20000);SampleLost=Wire.Number(e,"sampleLost");LogLost=Wire.Number(e,"logLost");uint known=Wire.UInt(e,"known"),available=Wire.UInt(e,"available"),selected=Wire.UInt(e,"selected");for(int i=0;i<31;++i){Signals[i].Known=(known&(1u<<i))!=0;Signals[i].Supported=(available&(1u<<i))!=0;Signals[i].Selected=(selected&(1u<<i))!=0;Signals[i].Refresh();}break;}
   case "data":{SourceChanged(Wire.Number(e,"sim")!=0);SampleLost=Math.Max(SampleLost,Wire.Number(e,"lost"));if(e.TryGetProperty("v",out var rows)&&rows.ValueKind==JsonValueKind.Array)foreach(var v in rows.EnumerateArray()){if(v.ValueKind!=JsonValueKind.Array||v.GetArrayLength()!=3)continue;int id=v[0].GetInt32();if(id<0||id>=31)continue;long? value=v[1].ValueKind==JsonValueKind.Null?null:v[1].GetInt64();uint at=v[2].GetUInt32();Signals[id].Sample(value,at,Clock.At(Now,at));}break;}
   case "logs":{LogLost+=Wire.Number(e,"lost");if(e.TryGetProperty("rows",out var rows)&&rows.ValueKind==JsonValueKind.Array)foreach(var v in rows.EnumerateArray())if(v.ValueKind==JsonValueKind.String)NewLog?.Invoke(v.GetString()??"");break;}
   case "race":{RaceEnabled=Wire.Number(e,"enabled")!=0;RaceValid=Wire.Number(e,"valid")!=0;RaceReady=Wire.Number(e,"ready")!=0;RaceRunning=Wire.Number(e,"running")!=0;RaceLaunch=Wire.UInt(e,"launch");if(e.TryGetProperty("records",out var rows)&&rows.ValueKind==JsonValueKind.Array){int i=0;foreach(var v in rows.EnumerateArray()){if(i>=5||v.ValueKind!=JsonValueKind.Array||v.GetArrayLength()<5)break;var target=Races[i++];target.LastMs=v[0].GetUInt32();target.BestMs=v[1].GetUInt32();target.Trap10=v[2].GetUInt32();target.Runs=v[4].GetUInt32();target.Refresh();}}break;}
   case "dtc_begin":pendingRevision=Wire.Number(e,"rev");pendingFaults=[];pendingMessage=Wire.Text(e,"message");pendingMil=(int)Wire.Number(e,"mil",-1);break;
   case "dtc_rows":if(Wire.Number(e,"rev")==pendingRevision&&e.TryGetProperty("rows",out var faults)&&faults.ValueKind==JsonValueKind.Array){int group=(int)Wire.Number(e,"group");foreach(var v in faults.EnumerateArray()){if(pendingFaults.Count>=96||v.ValueKind!=JsonValueKind.Array||v.GetArrayLength()<2)continue;pendingFaults.Add(new(Wire.Dtc(v[0].GetUInt16()),group==0?"Confirmada":group==1?"Pendente":"Permanente",v[1].GetString()??"—",v.GetArrayLength()>2?v[2].GetString()??"":"Consulte o detalhe na IHM"));}}break;
   case "dtc_end":if(Wire.Number(e,"rev")==pendingRevision){Faults.Clear();foreach(var v in pendingFaults)Faults.Add(v);DtcMessage=pendingMessage;Mil=pendingMil;pendingRevision=-1;}break;
  }Touch();
 }
 public void Touch(){Changed(nameof(Source));Changed(nameof(ObdState));}
 public void Invalidate(){foreach(var s in Signals)s.Invalidate();Link=Reading=RaceReady=RaceRunning=RaceValid=false;Message="Conexão USB encerrada. Leituras anteriores invalidadas.";Touch();}
}
public class Preferences {
 public int[] Cards{get;set;}=[0,1,2,15,7,8,5,11];public int[] Graphs{get;set;}=[0,1,7];public string LastPort{get;set;}="";public string RecordFolder{get;set;}=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"EPROJECTS DRIVE Studio","Sessões");
 static string FilePath=>Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"EPROJECTS","DriveStudio","settings.json");
 public static Preferences Load(){try{var p=JsonSerializer.Deserialize<Preferences>(File.ReadAllText(FilePath));if(p!=null&&p.Cards.Length==8&&p.Graphs.Length==3&&p.Cards.Concat(p.Graphs).All(x=>x>=0&&x<31)&&!string.IsNullOrWhiteSpace(p.RecordFolder))return p;}catch{}return new();}
 public void Save(){try{Directory.CreateDirectory(Path.GetDirectoryName(FilePath)!);File.WriteAllText(FilePath+".tmp",JsonSerializer.Serialize(this));File.Move(FilePath+".tmp",FilePath,true);}catch{}}
}
