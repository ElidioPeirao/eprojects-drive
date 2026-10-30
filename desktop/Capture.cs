using System.Collections.Concurrent;
using System.Diagnostics;
using System.Globalization;
using System.Text;
using System.Text.Json;

namespace DriveStudio;
public sealed record CaptureItem(long Ms,string Utc,string Line);
public sealed class CaptureSession : IAsyncDisposable {
 readonly BlockingCollection<CaptureItem> queue=new(20000);readonly Task worker;readonly Stopwatch clock=Stopwatch.StartNew();readonly string capture;long dropped,rows,rawLines,invalid;Exception? error;int closed;readonly DateTime started=DateTime.UtcNow;
 public string Folder{get;}public string JournalPath=>Path.Combine(Folder,"sessao.drive");public long Dropped=>Interlocked.Read(ref dropped);public long RowCount=>Interlocked.Read(ref rows);public Exception? Error=>error;public TimeSpan Duration=>clock.Elapsed;
 readonly StreamWriter journal,csv,monitor,raw;readonly (string Name,string Unit,int D)[] catalog;
 public CaptureSession(string parent,string capture,IEnumerable<string>? seed=null){this.capture=capture;Directory.CreateDirectory(parent);string name=DateTime.Now.ToString("yyyy-MM-dd_HH-mm-ss");Folder=Path.Combine(parent,name);for(int n=2;Directory.Exists(Folder);++n)Folder=Path.Combine(parent,name+"_"+n);Directory.CreateDirectory(Folder);
  journal=new(JournalPath,false,new UTF8Encoding(false));csv=new(Path.Combine(Folder,"telemetria.csv"),false,new UTF8Encoding(true));monitor=new(Path.Combine(Folder,"monitor.log"),false,new UTF8Encoding(false));raw=new(Path.Combine(Folder,"usb_bruto.log"),false,new UTF8Encoding(false));
  catalog=new DeviceModel().Signals.Select(v=>(v.Name,v.Unit,v.Decimals)).ToArray();journal.WriteLine(JsonSerializer.Serialize(new{format="drive-session",version=1,app="DRIVE Studio 1.1.0",createdUtc=started.ToString("O"),capture}));csv.WriteLine("DataUTC;TempoCapturaMs;TempoAparelhoMs;AmostraAparelhoMs;SensorID;Indicador;Valor;Unidade;Origem;Valido");
  worker=Task.Run(WriteLoop);if(seed!=null)foreach(var line in seed)Enqueue(line);
 }
 public void Enqueue(string line){if(Volatile.Read(ref closed)!=0)return;try{if(!queue.TryAdd(new(clock.ElapsedMilliseconds,DateTime.UtcNow.ToString("O"),line)))Interlocked.Increment(ref dropped);}catch(InvalidOperationException){}}
 static string Cell(string s){if(s.Length>0&&"=+-@\t\r".Contains(s[0]))s="'"+s;return "\""+s.Replace("\"","\"\"")+"\"";}
 void WriteLoop(){try{foreach(var item in queue.GetConsumingEnumerable()){
   journal.WriteLine(JsonSerializer.Serialize(new{ms=item.Ms,utc=item.Utc,line=item.Line}));raw.WriteLine(item.Utc+" "+item.Line);Interlocked.Increment(ref rawLines);
   try { using var doc=Wire.Parse(item.Line);if(doc==null){monitor.WriteLine(item.Utc+" [USB] "+item.Line);continue;}var e=doc.RootElement;string type=Wire.Text(e,"type");
   if(type=="meta"){int id=(int)Wire.Number(e,"id",-1);if(id>=0&&id<31)catalog[id]=(Wire.Text(e,"name",catalog[id].Name),Wire.Text(e,"unit",catalog[id].Unit),(int)Math.Clamp(Wire.Number(e,"d"),0,6));}
   else if(type=="logs"&&e.TryGetProperty("rows",out var logs)){long lost=Wire.Number(e,"lost");if(lost>0)monitor.WriteLine(item.Utc+" [LACUNA NO APARELHO] "+lost+" linhas indisponíveis");foreach(var row in logs.EnumerateArray())monitor.WriteLine(item.Utc+" "+row.GetString());}
   else if(type=="data"&&e.TryGetProperty("v",out var values)){string source=capture=="pc_demo"?"DEMO_PC":Wire.Number(e,"sim")!=0?"TESTE_IHM":"OBD";foreach(var v in values.EnumerateArray()){if(v.ValueKind!=JsonValueKind.Array||v.GetArrayLength()!=3)continue;int id=v[0].GetInt32();if(id<0||id>=31)continue;bool valid=v[1].ValueKind==JsonValueKind.Number;string value=valid?(v[1].GetInt64()/Math.Pow(10,catalog[id].D)).ToString("F"+catalog[id].D,SignalVm.Pt):"";csv.WriteLine(string.Join(';',Cell(item.Utc),item.Ms.ToString(CultureInfo.InvariantCulture),Wire.Number(e,"t").ToString(CultureInfo.InvariantCulture),v[2].GetUInt32().ToString(CultureInfo.InvariantCulture),id.ToString(),Cell(catalog[id].Name),value,Cell(catalog[id].Unit),source,valid?"1":"0"));Interlocked.Increment(ref rows);}}
  }catch(Exception ex)when(ex is JsonException or InvalidOperationException or FormatException or OverflowException or ArgumentOutOfRangeException or IndexOutOfRangeException){Interlocked.Increment(ref invalid);monitor.WriteLine(item.Utc+" [PROTOCOLO] Quadro inválido preservado no arquivo bruto: "+ex.GetType().Name);}
  }}catch(Exception ex){error=ex;}finally{foreach(var w in new[]{journal,csv,monitor,raw})try{w.Flush();w.Dispose();}catch(Exception ex){error??=ex;}}
 }
 public async ValueTask DisposeAsync(){if(Interlocked.Exchange(ref closed,1)!=0)return;queue.CompleteAdding();await worker.ConfigureAwait(false);clock.Stop();try{File.WriteAllText(Path.Combine(Folder,"resumo.json"),JsonSerializer.Serialize(new{application="DRIVE Studio",version="1.1.0",startedUtc=started.ToString("O"),endedUtc=DateTime.UtcNow.ToString("O"),durationMs=clock.ElapsedMilliseconds,capture,rawLines,telemetryRows=rows,writerQueueDropped=dropped,invalidFrames=invalid,error=error?.Message},new JsonSerializerOptions{WriteIndented=true}),new UTF8Encoding(false));}catch(Exception ex){error??=ex;}}
}
public sealed class ReplayPlayer : IDisposable {
 readonly string file;StreamReader reader;CaptureItem? next;long position;readonly Stopwatch clock=new();long baseMs;double speed=1;public bool Playing{get;private set;}public bool Ended{get;private set;}public long Position=>Playing?baseMs+(long)(clock.ElapsedMilliseconds*speed):position;public int Skipped{get;private set;}public string CaptureKind{get;private set;}="";
 public ReplayPlayer(string path){file=path;reader=new(path,Encoding.UTF8);try{Header();next=Read();}catch{reader.Dispose();throw;}}
 void Header(){string? s=reader.ReadLine();using var d=JsonDocument.Parse(s??"{}");if(Wire.Text(d.RootElement,"format")!="drive-session"||Wire.Number(d.RootElement,"version")!=1)throw new InvalidDataException("Este arquivo não é uma sessão DRIVE v1.");CaptureKind=Wire.Text(d.RootElement,"capture");}
 CaptureItem? Read(){for(int n=0;n<500;++n){string? line=reader.ReadLine();if(line==null)return null;try{if(line.Length>65536)throw new InvalidDataException();using var d=JsonDocument.Parse(line);long ms=Wire.Number(d.RootElement,"ms",-1);string raw=Wire.Text(d.RootElement,"line");if(ms<0||raw.Length==0)throw new InvalidDataException();return new(ms,Wire.Text(d.RootElement,"utc"),raw);}catch{++Skipped;}}throw new InvalidDataException("Muitos registros inválidos na sessão.");}
 public void Play(){if(Ended)return;baseMs=position;clock.Restart();Playing=true;}public void Pause(){position=Position;Playing=false;clock.Stop();}
 public void Speed(double value){bool wasPlaying=Playing;Pause();speed=Math.Clamp(value,.25,8);if(wasPlaying)Play();}
 public int Advance(Action<string> receive){long target=Position;int n=0;while(next!=null&&next.Ms<=target&&n<500){receive(next.Line);position=next.Ms;next=Read();++n;}if(next==null){Ended=true;Playing=false;clock.Stop();}return n;}
 public void Restart(){reader.Dispose();reader=new(file,Encoding.UTF8);Header();next=Read();position=baseMs=0;Ended=false;clock.Reset();Play();}
 public void Dispose(){reader.Dispose();clock.Stop();Playing=false;}
}
public static class Seed {
 static ushort EncodeDtc(string code){if(code.Length!=5)return 0;int group="PCBU".IndexOf(code[0]);return group<0?(ushort)0:(ushort)((group<<14)|Convert.ToUInt16(code[1..],16));}
 static string Line(object value)=>Wire.Prefix+JsonSerializer.Serialize(value);
 public static IEnumerable<string> From(DeviceModel m){yield return Line(new{type="hello",proto=1,fw=m.Firmware,ui=m.Ui,signals=31,s=0,t=m.Now});foreach(var v in m.Signals)yield return Line(new{type="meta",id=v.Id,name=v.Name,unit=v.Unit,d=v.Decimals,s=0,t=m.Now});uint known=0,available=0,selected=0;foreach(var v in m.Signals){if(v.Known)known|=1u<<v.Id;if(v.Supported)available|=1u<<v.Id;if(v.Selected)selected|=1u<<v.Id;}
  yield return Line(new{type="status",s=0,t=m.Now,link=m.Link?1:0,reading=m.Reading?1:0,sim=m.Simulated?1:0,known,available,selected,rtt=m.Rtt,queries=m.Queries,errors=m.Errors,protocol=m.Protocol,peer=m.Peer,profile=m.Profile,message=m.Message,shift=m.ShiftRpm});
  yield return Line(new{type="data",s=0,t=m.Now,sim=m.Simulated?1:0,lost=m.SampleLost,v=m.Signals.Select(v=>new object?[]{v.Id,v.Raw,v.SampleAt}).ToArray()});
  yield return Line(new{type="race",s=0,t=m.Now,sim=m.Simulated?1:0,enabled=m.RaceEnabled?1:0,valid=m.RaceValid?1:0,ready=m.RaceReady?1:0,running=m.RaceRunning?1:0,launch=m.RaceLaunch,records=m.Races.Select(v=>new uint[]{v.LastMs,v.BestMs,v.Trap10,0,v.Runs}).ToArray()});
  yield return Line(new{type="dtc_begin",s=0,t=m.Now,rev=0,mil=m.Mil,message=m.DtcMessage});
  for(int group=0;group<3;group++){var category=group==0?"Confirmada":group==1?"Pendente":"Permanente";var faults=m.Faults.Where(f=>f.Category==category).Select(f=>new object[]{EncodeDtc(f.Code),f.Ecu,f.Description}).ToArray();yield return Line(new{type="dtc_rows",s=0,t=m.Now,rev=0,group,rows=faults});}
  yield return Line(new{type="dtc_end",s=0,t=m.Now,rev=0});
 }
}
