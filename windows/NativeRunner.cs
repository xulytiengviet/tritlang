// SPDX-License-Identifier: GPL-3.0-only
using System.Diagnostics;
using System.Text;
namespace TritStudio;
internal static class NativeRunner
{
    internal static string Exe => Path.Combine(AppContext.BaseDirectory,"tritnative.exe");
    internal static async Task<(int Code,string Output,string Error)> ExecuteAsync(IEnumerable<string> args)
    {
        if(!File.Exists(Exe))throw new FileNotFoundException("Thiếu tritnative.exe. Cài đầy đủ TritLang Studio hoặc giải nén bản portable ZIP.",Exe);
        var start=new ProcessStartInfo(Exe){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,StandardOutputEncoding=Encoding.UTF8,StandardErrorEncoding=Encoding.UTF8,WorkingDirectory=AppContext.BaseDirectory};
        foreach(string a in args)start.ArgumentList.Add(a);
        using var p=Process.Start(start)??throw new Exception("Không thể khởi động native runtime");
        var output=p.StandardOutput.ReadToEndAsync();var error=p.StandardError.ReadToEndAsync();
        await p.WaitForExitAsync().ConfigureAwait(false);return(p.ExitCode,await output.ConfigureAwait(false),await error.ConfigureAwait(false));
    }
    internal static async Task<string> ScriptAsync(string source,string? root)
    {
        var temp=Path.Combine(Path.GetTempPath(),"trit-"+Guid.NewGuid().ToString("N")+".trit");
        try{
            await File.WriteAllTextAsync(temp,source,new UTF8Encoding(false,true)).ConfigureAwait(false);
            var args=new List<string>{temp};if(!string.IsNullOrEmpty(root)){args.Add("--root");args.Add(root);}
            var r=await ExecuteAsync(args).ConfigureAwait(false);if(r.Code!=0)throw new Exception(r.Error);return r.Output;
        }finally{File.Delete(temp);}
    }
}
