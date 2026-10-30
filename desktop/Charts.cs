using System.Globalization;
using System.Windows;
using System.Windows.Media;
namespace DriveStudio;
public class ChartSurface : FrameworkElement {
 public DeviceModel? Model;public int[] Channels=[0,1,7];public int Seconds=60;public static readonly Color[] Palette=[Color.FromRgb(255,129,38),Color.FromRgb(80,198,255),Color.FromRgb(172,223,104)];
 void Label(DrawingContext d,string text,double x,double y,Brush color,double size=11,bool bold=false){var f=new FormattedText(text,CultureInfo.GetCultureInfo("pt-BR"),FlowDirection.LeftToRight,new Typeface(new FontFamily("Segoe UI"),FontStyles.Normal,bold?FontWeights.SemiBold:FontWeights.Normal,FontStretches.Normal),size,color,VisualTreeHelper.GetDpi(this).PixelsPerDip);d.DrawText(f,new Point(x,y));}
 protected override void OnRender(DrawingContext d){base.OnRender(d);if(ActualWidth<120||ActualHeight<80||Model==null)return;double width=ActualWidth,height=ActualHeight;d.DrawRectangle(Brushes.Transparent,null,new Rect(0,0,width,height));int lanes=Channels.Length;double top=22,bottom=22,gap=20,lane=(height-top-bottom-gap*(lanes-1))/lanes;double left=10,right=width-62;var muted=new SolidColorBrush(Color.FromRgb(123,139,162));var grid=new Pen(new SolidColorBrush(Color.FromArgb(45,95,116,145)),1);double now=Model.Time;Label(d,Model.Source,10,0,muted,9);Label(d,"TEMPO / "+Seconds+" s",Math.Max(10,width-125),0,muted,9);
  for(int channel=0;channel<lanes;++channel){int id=Math.Clamp(Channels[channel],0,30);var signal=Model.Signals[id];double y=top+channel*(lane+gap);var color=new SolidColorBrush(Palette[channel%3]);double origin=y+25,plotH=lane-34;if(plotH<15)continue;var visible=signal.Points.Where(p=>p.Time>=now-Seconds&&p.Time<=now+.2&&!double.IsNaN(p.Value)).ToArray();double low=visible.Length==0?0:visible.Min(p=>p.Value),high=visible.Length==0?100:visible.Max(p=>p.Value);double pad=Math.Max(.5,(high-low)*.12);if(high==low)pad=Math.Max(1,Math.Abs(high)*.1);low-=pad;high+=pad;
   Label(d,signal.Name+"  ·  "+signal.NiceUnit,left,y,color,11,true);Label(d,signal.Display,right-80,y,Brushes.White,12,true);
   for(int x=0;x<=6;++x){double xx=left+(right-left)*x/6;d.DrawLine(grid,new Point(xx,origin),new Point(xx,origin+plotH));if(channel==lanes-1)Label(d,(-Seconds+Seconds*x/6)+"s",xx,origin+plotH+5,muted,9);}
   for(int row=0;row<=2;++row){double yy=origin+plotH*row/2;d.DrawLine(grid,new Point(left,yy),new Point(right,yy));double value=high-(high-low)*row/2;Label(d,value.ToString("0.##",SignalVm.Pt),right+8,yy-6,muted,9);}
   var geo=new StreamGeometry();using(var c=geo.Open()){bool start=false;foreach(var p in signal.Points){if(p.Time<now-Seconds||p.Time>now+.2)continue;if(double.IsNaN(p.Value)){start=false;continue;}double xx=left+(p.Time-now+Seconds)/Seconds*(right-left),yy=origin+plotH-(p.Value-low)/(high-low)*plotH;if(!start){c.BeginFigure(new Point(xx,yy),false,false);start=true;}else c.LineTo(new Point(xx,yy),true,false);}}geo.Freeze();d.PushClip(new RectangleGeometry(new Rect(left,origin,right-left,plotH)));d.DrawGeometry(null,new Pen(new SolidColorBrush(Color.FromArgb(30,Palette[channel%3].R,Palette[channel%3].G,Palette[channel%3].B)),7),geo);d.DrawGeometry(null,new Pen(color,1.8),geo);d.Pop();if(visible.Length==0)Label(d,"Aguardando amostras desse indicador",left+12,origin+plotH/2-6,muted,11);
  }
 }
}
public class CardVm : Notify {
 SignalVm selected;public System.Collections.ObjectModel.ObservableCollection<SignalVm> Options{get;}
 public SignalVm Signal{get=>selected;set{if(Set(ref selected,value))Changed(nameof(Signal));}}
 public CardVm(System.Collections.ObjectModel.ObservableCollection<SignalVm> options,int id){Options=options;selected=options[Math.Clamp(id,0,30)];}
}
public sealed record SessionRow(string Name,string Date,string Rows,string Duration,string Mode,string Folder);
