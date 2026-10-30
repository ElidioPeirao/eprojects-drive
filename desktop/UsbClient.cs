using System.IO.Ports;
using System.Text;
namespace DriveStudio;
public sealed class UsbClient : IAsyncDisposable {
 SerialPort? port;CancellationTokenSource? cancel;Task? worker;readonly object sync=new();int connected;
 public event Action<string>? Line;public event Action<string>? Closed;public bool IsOpen=>Volatile.Read(ref connected)!=0;
 public static string[] Ports()=>SerialPort.GetPortNames().OrderBy(p=>int.TryParse(p.AsSpan(3),out int n)?n:int.MaxValue).ToArray();
 public async Task ConnectAsync(string name){if(!System.Text.RegularExpressions.Regex.IsMatch(name,"^COM[1-9][0-9]*$"))throw new ArgumentException("Selecione uma porta COM válida.");await DisconnectAsync();var p=new SerialPort(name,115200,Parity.None,8,StopBits.One){DtrEnable=false,RtsEnable=false,Handshake=Handshake.None,ReadTimeout=150,WriteTimeout=500,Encoding=Encoding.UTF8,ReadBufferSize=65536,WriteBufferSize=4096};try{await Task.Run(p.Open);}catch{p.Dispose();throw;}port=p;cancel=new();Volatile.Write(ref connected,1);var token=cancel.Token;worker=Task.Run(()=>ReadLoop(p,token));Send("PC:HELLO");}
 public void Send(string command){if(command!="PC:HELLO"&&command!="PC:PING"&&command!="PC:BYE"&&command!="PC:DTC:READ"&&command!="PC:DTC:CANCEL"&&command!="PC:DTC:CLEAR:CONFIRM")throw new ArgumentException("Comando fora do protocolo de acompanhamento.");lock(sync){if(port?.IsOpen==true)port.Write(command+"\n");}}
 void ReadLoop(SerialPort p,CancellationToken token){var pending=new StringBuilder();string reason="Conexão USB encerrada";try{while(!token.IsCancellationRequested){try{string chunk=p.ReadExisting();if(chunk.Length==0){Thread.Sleep(10);continue;}foreach(char ch in chunk){if(ch=='\r')continue;if(ch=='\n'){if(pending.Length>0){Line?.Invoke(pending.ToString());pending.Clear();}}else if(ch=='\0')continue;else if(pending.Length<16384)pending.Append(ch);else{pending.Clear();Line?.Invoke("[USB] Linha acima do limite; descartada.");}}}catch(TimeoutException){}}}catch(Exception ex){if(!token.IsCancellationRequested)reason="USB: "+ex.Message;}finally{if(Interlocked.Exchange(ref connected,0)!=0)Closed?.Invoke(reason);}}
 public async Task DisconnectAsync(){try{if(IsOpen)Send("PC:BYE");}catch{}cancel?.Cancel();if(worker!=null)try{await worker;}catch{}lock(sync){try{port?.Close();}catch{}port?.Dispose();port=null;}cancel?.Dispose();cancel=null;worker=null;Volatile.Write(ref connected,0);}
 public async ValueTask DisposeAsync()=>await DisconnectAsync();
}
