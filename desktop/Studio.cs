using System;
using System.IO;
using System.Drawing;
using System.Reflection;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

[assembly: AssemblyTitle("Intona Studio")]
[assembly: AssemblyCompany("Magnexis")]
[assembly: AssemblyVersion("0.4.2.0")]

sealed class Studio : Form {
    const string Home = "https://intona.invalid/";
    readonly WebView2 view = new WebView2();
    readonly bool test;
    readonly Timer timeout = new Timer { Interval = 25000 };

    [STAThread]
    static int Main(string[] args) {
        Application.EnableVisualStyles();
        bool check = args.Length == 1 && args[0] == "--self-test";
        if (check) Environment.ExitCode = 1;
        using (var studio = new Studio(check)) Application.Run(studio);
        return Environment.ExitCode;
    }

    Studio(bool check) {
        test = check;
        Text = "Intona Studio 0.4.2  ·  Magnexis";
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        BackColor = Color.FromArgb(8,15,27);
        ClientSize = new Size(1024,850);
        MinimumSize = new Size(720,540);
        StartPosition = FormStartPosition.CenterScreen;
        if (test) { Opacity = 0; ShowInTaskbar = false; }
        view.Dock = DockStyle.Fill;
        view.DefaultBackgroundColor = BackColor;
        Controls.Add(view);
        Shown += Start;
        timeout.Tick += delegate { Close(); };
        FormClosed += delegate { timeout.Dispose(); };
    }

    async void Start(object sender, EventArgs args) {
        if (test) timeout.Start();
        try {
            var folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "Magnexis", "Intona", test ? "TestProfile" : "StudioProfile");
            var env = await CoreWebView2Environment.CreateAsync(null, folder);
            if (IsDisposed) return;
            await view.EnsureCoreWebView2Async(env);
            var core = view.CoreWebView2;
            core.Settings.AreHostObjectsAllowed = false;
            core.Settings.AreDefaultContextMenusEnabled = false;
            core.Settings.IsWebMessageEnabled = test;
            core.NewWindowRequested += (s,e) => e.Handled = true;
            core.NavigationStarting += (s,e) => e.Cancel = e.Uri != Home;
            core.AddWebResourceRequestedFilter("https://*/*", CoreWebView2WebResourceContext.All);
            core.WebResourceRequested += (s,e) => {
                e.Response = e.Request.Uri == Home
                    ? env.CreateWebResourceResponse(Assembly.GetExecutingAssembly().GetManifestResourceStream("Studio.html"),
                        200, "OK", "Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store")
                    : env.CreateWebResourceResponse(null, 404, "Not Found", "");
            };
            bool exportRequested = false;
            core.DownloadStarting += (s,e) => {
                if (!e.DownloadOperation.Uri.StartsWith("blob:" + Home, StringComparison.Ordinal)) {
                    e.Cancel = true;
                    return;
                }
                if (test) {
                    exportRequested = e.ResultFilePath.EndsWith(".wav", StringComparison.OrdinalIgnoreCase);
                    e.Cancel = true;
                    return;
                }
                using (var dialog = new SaveFileDialog()) {
                    bool graph = e.ResultFilePath.EndsWith(".json", StringComparison.OrdinalIgnoreCase);
                    dialog.Filter = graph ? "Intona graph|*.json" : "Wave audio|*.wav";
                    dialog.FileName = graph ? "Intona-graph.json" : "Intona-vocal.wav";
                    if (dialog.ShowDialog(this) == DialogResult.OK) e.ResultFilePath = dialog.FileName;
                    else e.Cancel = true;
                }
            };
            if (test) {
                core.IsMuted = true;
                core.WebMessageReceived += (s,e) => {
                    if (exportRequested && e.Source == Home && e.TryGetWebMessageAsString() == "pass") Environment.ExitCode = 0;
                    Close();
                };
                core.NavigationCompleted += async (s,e) => {
                    if (!e.IsSuccess) { Close(); return; }
                    await core.ExecuteScriptAsync(@"(async()=>{
                      const b=new AudioBuffer({length:48000,sampleRate:48000,numberOfChannels:1});
                      const samples=b.getChannelData(0);
                      for(let i=0;i<samples.length;i++)samples[i]=.45*Math.sin(i*447*2*Math.PI/48000);
                      const out=new DataView(await (await wav(b)).arrayBuffer());
                      let n=0;for(let i=48044;i<out.byteLength-2;i+=2)
                        if(out.getInt16(i,true)<0 && out.getInt16(i+2,true)>=0)n++;
                      const acTest=new OfflineAudioContext(1,48000,48000);
                      await acTest.audioWorklet.addModule('data:text/javascript;charset=utf-8,'+encodeURIComponent(processor));
                      const fx=new AudioWorkletNode(acTest,'intona',{outputChannelCount:[1],processorOptions:{mod,p}});
                      const source=acTest.createBufferSource(); source.buffer=b;
                      source.connect(fx).connect(acTest.destination); source.start();
                      const live=(await acTest.startRendering()).getChannelData(0);
                      const link=document.createElement('a');link.download='Intona-selftest.wav';
                      link.href=URL.createObjectURL(await wav(b));link.click();
                      await new Promise(done=>setTimeout(done,1200));
                      const branded=document.title.includes('0.4.2') && document.querySelector('link[rel=icon]').href.startsWith('data:image/svg+xml;base64,');
                      chrome.webview.postMessage(branded && live.some(x=>x>.3) && isSecureContext && typeof AudioWorkletNode==='function'
                        && out.byteLength===96044 && Math.abs(n-220)<=1 && document.querySelector('canvas')?'pass':'fail')
                    })().catch(()=>chrome.webview.postMessage('fail'))");
                };
            }
            core.Navigate(Home);
        } catch (Exception ex) {
            if (!test) MessageBox.Show("Intona could not start. Check the Microsoft Edge WebView2 Runtime and extract all application files.\n\n" + ex.Message, Text);
            Environment.ExitCode = 1;
            Close();
        }
    }
}
