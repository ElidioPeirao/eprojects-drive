using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;
namespace DriveStudio;
internal static class WindowBounds {
 [StructLayout(LayoutKind.Sequential)]struct Point{public int X,Y;}
 [StructLayout(LayoutKind.Sequential)]struct MinMax{public Point Reserved,MaxSize,MaxPosition,MinTrack,MaxTrack;}
 [StructLayout(LayoutKind.Sequential)]struct Rect{public int Left,Top,Right,Bottom;}
 [StructLayout(LayoutKind.Sequential)]struct MonitorInfo{public int Size;public Rect Monitor,Work;public uint Flags;}
 [DllImport("user32.dll")]static extern nint MonitorFromWindow(nint hwnd,uint flags);
 [DllImport("user32.dll")]static extern bool GetMonitorInfo(nint monitor,ref MonitorInfo info);
 public static void Attach(Window window){HwndSource.FromHwnd(new WindowInteropHelper(window).Handle)?.AddHook(Hook);}
 static nint Hook(nint hwnd,int msg,nint wp,nint lp,ref bool handled){if(msg!=0x24)return 0;var info=new MonitorInfo{Size=Marshal.SizeOf<MonitorInfo>()};if(!GetMonitorInfo(MonitorFromWindow(hwnd,2),ref info))return 0;var mm=Marshal.PtrToStructure<MinMax>(lp);mm.MaxPosition.X=info.Work.Left-info.Monitor.Left;mm.MaxPosition.Y=info.Work.Top-info.Monitor.Top;mm.MaxSize.X=info.Work.Right-info.Work.Left;mm.MaxSize.Y=info.Work.Bottom-info.Work.Top;Marshal.StructureToPtr(mm,lp,false);handled=true;return 0;}
}
