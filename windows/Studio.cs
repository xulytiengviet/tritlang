// SPDX-License-Identifier: GPL-3.0-only
using System.Diagnostics;
using System.Drawing;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

namespace TritStudio;
internal static class Entry
{
    [STAThread] static int Main(string[] args)
    {
        try {
            if(args.Length==2 && args[0]=="--audit"){File.WriteAllText(args[1],Audit.Run(),new UTF8Encoding(false));return 0;}
            if(args.Length==3 && args[0]=="--run-file"){File.WriteAllText(args[2],Engine.Run(File.ReadAllText(args[1])),new UTF8Encoding(false));return 0;}
            ApplicationConfiguration.Initialize();
            using var form=new Studio();
            if(args.Length==2 && args[0]=="--smoke"){
                int code=1;
                form.Shown+=(_,_)=>form.BeginInvoke((Action)(()=>{try{form.Smoke();File.WriteAllText(args[1],"PASS UI "+RuntimeInformation.ProcessArchitecture);code=0;}finally{form.Close();}}));
                Application.Run(form);return code;
            }
            if(args.Length==1)form.LoadPath(args[0]);
            Application.Run(form);return 0;
        }catch(Exception e){if(args.Length>=2 && args[0].StartsWith("--")){try{File.WriteAllText(args[^1],"FAIL "+e);}catch{}return 1;}MessageBox.Show(e.Message,"TritLang");return 1;}
    }
}
internal sealed class Studio:Form
{
    static readonly Color Navy=Color.FromArgb(5,19,39), Panel=Color.FromArgb(11,30,53), Ink=Color.FromArgb(223,239,238), Mint=Color.FromArgb(108,240,188);
    internal const string Demo="// TritLang Studio 1.0 RC1 - Reference VM\n<text(\"Xin chào Việt Nam\")>;\n<\".... . .-.. .-.. ---\">;\nlet x = bt(\"+-0\");\n<digits(x)>;\n<ring27(-1)>;\n<crt(2,5)>;\nlet w = vec(1,0,-1);\nlet v = vec(5,3,2);\n<dot(w,v)>;\n<activate(dot(w,v))>;\n";
    readonly RichTextBox editor=new(), result=new();
    readonly ToolStripStatusLabel status=new();
    readonly ToolStripButton toggle=new("-0+");
    string? file, dataRoot; bool encoded,dirty,loading,nativeBusy;
    public Studio()
    {
        Text="-0+  TritLang Studio 1.0 RC1";MinimumSize=new(720,470);Size=new(1050,720);StartPosition=FormStartPosition.CenterScreen;BackColor=Navy;ForeColor=Ink;Font=new("Segoe UI",10);KeyPreview=true;
        using var ico=System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath);if(ico!=null)Icon=(System.Drawing.Icon)ico.Clone();
        var root=new TableLayoutPanel{Dock=DockStyle.Fill,RowCount=3,ColumnCount=1,BackColor=Navy};
        root.RowStyles.Add(new RowStyle(SizeType.AutoSize));root.RowStyles.Add(new RowStyle(SizeType.Percent,100));root.RowStyles.Add(new RowStyle(SizeType.AutoSize));Controls.Add(root);
        var tools=new ToolStrip{GripStyle=ToolStripGripStyle.Hidden,BackColor=Panel,ForeColor=Ink,Padding=new(8,5,8,5),Dock=DockStyle.Fill,RenderMode=ToolStripRenderMode.System};
        root.Controls.Add(tools,0,0);
        void Button(string label,Action run){var b=new ToolStripButton(label){ForeColor=Ink,DisplayStyle=ToolStripItemDisplayStyle.Text};b.Click+=(_,_)=>run();tools.Items.Add(b);}
        Button("Mới",()=>NewFile());Button("Mở",OpenFile);Button("Lưu",()=>Save(false));tools.Items.Add(new ToolStripSeparator());
        Button("▶ CVNSS F7",async()=>await RunNative());Button("VM F5",()=>Run(false));Button("TritIR F6",()=>Run(true));Button("Thư mục",ChooseRoot);Button("Stream",()=>{using var dialog=new StreamForm();dialog.ShowDialog(this);});Button("CLI",OpenTerminal);Button("Mẫu native",()=>{if(Confirm()){SetSource(NativeDemo,false,null);}});Button("Ví dụ",()=>{if(Confirm())SetSource(Demo,false,null);});
        toggle.ForeColor=Mint;toggle.CheckOnClick=false;toggle.ToolTipText="Chuyển toàn bộ nguồn sang ký hiệu -0+ hoặc ngược lại";toggle.Click+=(_,_)=>Toggle();tools.Items.Add(toggle);
        Button("Hàm / F1",Help);Button("Audit",()=>ActionSafe(()=>result.Text=Audit.Run()));
        var split=new SplitContainer{Dock=DockStyle.Fill,Orientation=Orientation.Vertical,BackColor=Panel,SplitterWidth=6};root.Controls.Add(split,0,1);
        Configure(editor,false);Configure(result,true);split.Panel1.Controls.Add(Wrap("SOURCE  /  .trit",editor));split.Panel2.Controls.Add(Wrap("TERMINAL  /  OUTPUT",result));split.SizeChanged+=(_,_)=>{if(split.Width>500&&split.SplitterDistance<200)split.SplitterDistance=split.Width/2;};
        var bar=new StatusStrip{BackColor=Panel,ForeColor=Mint,SizingGrip=false,Dock=DockStyle.Fill};bar.Items.Add(status);root.Controls.Add(bar,0,2);
        editor.TextChanged+=(_,_)=>{if(!loading){dirty=true;UpdateStatus();}};editor.SelectionChanged+=(_,_)=>UpdateStatus();
        FormClosing+=(_,e)=>{if(nativeBusy||!Confirm())e.Cancel=true;};
        KeyDown+=(_,e)=>{if(e.KeyCode==Keys.F5){Run(false);e.SuppressKeyPress=true;}else if(e.KeyCode==Keys.F6){Run(true);e.SuppressKeyPress=true;}else if(e.KeyCode==Keys.F7){_=RunNative();e.SuppressKeyPress=true;}else if(e.KeyCode==Keys.F1){Help();e.SuppressKeyPress=true;}else if(e.Control&&e.KeyCode==Keys.S){Save(e.Shift);e.SuppressKeyPress=true;}else if(e.Control&&e.KeyCode==Keys.O){OpenFile();e.SuppressKeyPress=true;}else if(e.Control&&e.KeyCode==Keys.N){NewFile();e.SuppressKeyPress=true;}};
        SetSource(NativeDemo,false,null);result.Text="CVNSS4.0 / -0+\nF7: Chạy native · F5: VM cũ · F6: IR cũ\nStream: xử lý tệp lớn";
    }
    static void Configure(RichTextBox box,bool readOnly){box.Dock=DockStyle.Fill;box.BackColor=Navy;box.ForeColor=readOnly?Mint:Ink;box.Font=new("Consolas",12);box.BorderStyle=BorderStyle.None;box.WordWrap=false;box.ReadOnly=readOnly;box.AcceptsTab=!readOnly;box.DetectUrls=false;box.MaxLength=1179648;box.ScrollBars=RichTextBoxScrollBars.Both;}
    static Control Wrap(string title,Control body){var p=new TableLayoutPanel{Dock=DockStyle.Fill,RowCount=2,ColumnCount=1,Padding=new(10),BackColor=Navy};p.RowStyles.Add(new RowStyle(SizeType.AutoSize));p.RowStyles.Add(new RowStyle(SizeType.Percent,100));p.Controls.Add(new Label{Text=title,AutoSize=true,ForeColor=Mint,Padding=new(0,0,0,7)},0,0);p.Controls.Add(body,0,1);return p;}
    void UpdateStatus(){if(IsDisposed)return;status.Text=$"{(encoded?"-0+ UTF-8":"TritLang")}  |  {Path.GetFileName(file??"untitled.trit")}{(dirty?" *":"")}  |  Dòng {editor.GetLineFromCharIndex(editor.SelectionStart)+1}  |  {RuntimeInformation.ProcessArchitecture}  |  F5 VM · F6 IR · F7 Native";}
    void SetSource(string s,bool e,string? path){loading=true;try{editor.Text=s;encoded=e;toggle.Checked=e;file=path;dirty=false;editor.SelectionStart=0;}finally{loading=false;UpdateStatus();}}
    string Source()=>encoded?Engine.Decode(editor.Text):editor.Text;
    void ActionSafe(Action a){try{a();}catch(Exception e){result.Text="ERROR\n"+e.Message;}}
    void Run(bool ir)=>ActionSafe(()=>{result.Text=ir?Engine.IR(Source()):"> RUN\n"+Engine.Run(Source())+"\n\n> END";});
    internal const string NativeDemo="// CVNSS4.0 5.0.0-audit-safe\nhaml gapb_doiy(x) { traz x * @\"+-\"; }\ndath togq=0;\nlaph i trogp zays(1,6) { togq=togq+i; }\nxadb gapb_doiy(togq);\nxadb thuzk(\"TIẾNG VIỆT\");\nxadb @\"+-0\";\nxadb @@\"+-0\";\nxadb tylb_tihj(zays_sob(1,0,-1,-1,1,0),zays_sob(5,3,2),2);\n";
    async Task RunNative(){
        if(nativeBusy)return;
        nativeBusy=true;
        try{result.Text="> NATIVE RUN\n";result.Text="> NATIVE RUN\n"+await NativeRunner.ScriptAsync(Source(),dataRoot)+"\n> END";}
        catch(Exception e){result.Text="ERROR\n"+e.Message;}
        finally{nativeBusy=false;}
    }
    void ChooseRoot(){
        using var d=new FolderBrowserDialog{Description="Chọn thư mục cho phép script đọc và GHI. Chỉ chọn dữ liệu tin cậy; Cancel để tắt I/O."};
        if(d.ShowDialog()!=DialogResult.OK){dataRoot=null;result.Text="Native file I/O disabled";return;}
        dataRoot=MessageBox.Show("Cho phép chương trình đọc và ghi tệp trong thư mục này?\n"+d.SelectedPath,"TritLang",MessageBoxButtons.YesNo,MessageBoxIcon.Warning)==DialogResult.Yes?d.SelectedPath:null;
        result.Text=dataRoot==null?"Native file I/O disabled":"Native root: "+dataRoot;
    }
    void OpenTerminal()=>ActionSafe(()=>{Process.Start(new ProcessStartInfo("cmd.exe"){WorkingDirectory=AppContext.BaseDirectory,UseShellExecute=true});});
    bool Confirm(){if(!dirty)return true;var a=MessageBox.Show("Lưu thay đổi trước khi tiếp tục?","TritLang",MessageBoxButtons.YesNoCancel);return a==DialogResult.No||(a==DialogResult.Yes&&Save(false));}
    void NewFile(){if(Confirm()){dataRoot=null;SetSource("",false,null);result.Clear();}}
    void OpenFile(){if(!Confirm())return;using var d=new OpenFileDialog{Filter="TritLang (*.trit;*.trit0)|*.trit;*.trit0|Text (*.txt)|*.txt|All files|*.*"};if(d.ShowDialog()==DialogResult.OK)LoadPath(d.FileName);}
    internal void LoadPath(string p)=>ActionSafe(()=>{if(new FileInfo(p).Length>1200000)throw new Exception("Tệp quá lớn");var s=File.ReadAllText(p,new UTF8Encoding(false,true));bool e=Path.GetExtension(p).Equals(".trit0",StringComparison.OrdinalIgnoreCase);if(e)Engine.Decode(s);else if(s.Length>65536)throw new Exception("Nguồn quá dài");dataRoot=null;SetSource(s,e,p);});
    bool Save(bool asNew){try{string? p=file;if(asNew||p==null){using var d=new SaveFileDialog{Filter=encoded?"Trit -0+ (*.trit0)|*.trit0":"TritLang (*.trit)|*.trit",DefaultExt=encoded?"trit0":"trit",AddExtension=true,FileName=file==null?"program":Path.GetFileNameWithoutExtension(file)};if(d.ShowDialog()!=DialogResult.OK)return false;p=d.FileName;}if(encoded)Engine.Decode(editor.Text);else if(editor.Text.Length>65536)throw new Exception("Nguồn quá dài");File.WriteAllText(p,editor.Text,new UTF8Encoding(false,true));file=p;dirty=false;UpdateStatus();return true;}catch(Exception e){result.Text="ERROR\n"+e.Message;return false;}}
    void Toggle()=>ActionSafe(()=>{var text=encoded?Engine.Decode(editor.Text):Engine.Encode(editor.Text);bool next=!encoded;SetSource(text,next,null);dirty=true;UpdateStatus();});
    void Help(){result.Text="TRITLANG CVNSS4.0 / -0+\n\nhaml f(x) { traz x* @\"+-\"; }\ndath a=@\"+-0\";\nxadb f(a);\nxadb @@\"+-0\";\n\nlaph i trogp zays(1,6) { xadb i; }\nneub (a>0) { xadb a; } kac { xadb 0; }\n\nqet r trogp bagz(\"dulieu.csv\") { xadb cotf(r,1); }\nchuw, chujg, sob, thuzk, chuax, thay, maug\nbof_demb, tago, layb, baoj_caoj\ndocr, gi, noib: đọc, ghi, nối tệp\ntam_fany, chuw_sob, goij, mov_goij: tam phân, Base27\nvogl, vogl_fa, fa, crt: đại số vòng\nzays_sob, tikj, tylb_tihj, cikj_hodr: AI\n\nF7 compiler TLBC/1 + VM C++; F5/F6 VM tham chiếu cũ.\nCLI: bily_zikr nguon.trit ma.tlbc · civq_tra · jaiz_mas · thuch_thi.\ncodegen ma.tlbc ir|c|cpp|asm|wasm tep_ra\nprofile ma.tlbc · trace ma.tlbc [dong] · model tep.tlm\nCLI: tritnative hilf_mas tep.trit\nThư mục: cấp quyền đọc/ghi dữ liệu tin cậy.\nStream: TXT/CSV/TSV -> TEXT/JSON/GeoJSON/Markdown/YAML/CBOR.\n-0+ .trit0: 6 ký hiệu/byte UTF-8, không phải literal số.\nCtrl+O mở, Ctrl+S lưu, Ctrl+N tạo mới.";}
    internal void Smoke(){SetSource("<bt(\"+-0\")>;",false,null);Run(false);if(!result.Text.Contains("\n6\n"))throw new Exception("Run UI");Toggle();if(!encoded||Engine.Decode(editor.Text)!="<bt(\"+-0\")>;")throw new Exception("Encode UI");Run(true);if(!result.Text.Contains("PUSH_TEXT"))throw new Exception("IR UI");Toggle();if(encoded)throw new Exception("Decode UI");var actual=NativeRunner.ScriptAsync("fn f(x){return x*2;} print f(21);",null).GetAwaiter().GetResult();if(actual.Replace("\r\n","\n")!="42\n")throw new Exception("Native GUI bridge");dirty=false;}
}
