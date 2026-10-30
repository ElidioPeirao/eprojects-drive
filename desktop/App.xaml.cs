using System.Windows;
namespace DriveStudio;
public partial class App : Application {
 protected override async void OnStartup(StartupEventArgs e){base.OnStartup(e);if(e.Args.Length>0&&e.Args[0]=="--self-test"){try{string folder=e.Args.Length>1?e.Args[1]:Path.Combine(Path.GetTempPath(),"DriveStudioTests");await SelfTests.Run(folder);Shutdown(0);}catch(Exception ex){string folder=e.Args.Length>1?e.Args[1]:Path.GetTempPath();Directory.CreateDirectory(folder);File.WriteAllText(Path.Combine(folder,"self-test-error.txt"),ex.ToString());Shutdown(1);}return;}var window=new MainWindow();MainWindow=window;window.Show();}
}
