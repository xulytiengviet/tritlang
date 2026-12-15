// SPDX-License-Identifier: GPL-3.0-only
using System.Drawing;
using System.Windows.Forms;
namespace TritStudio;
internal sealed class StreamForm:Form
{
    readonly TextBox input=new(), output=new(), filter=new(), select=new(), ints=new(), lon=new(), lat=new(), old=new(), replacement=new(), filterCol=new(){Text="0"}, replaceCol=new(){Text="1"};
    readonly ComboBox from=new(){DropDownStyle=ComboBoxStyle.DropDownList}, format=new(){DropDownStyle=ComboBoxStyle.DropDownList};
    readonly CheckBox header=new(){Text="Dòng đầu là tên trường",AutoSize=true}, fold=new(){Text="Không phân biệt hoa thường khi lọc",AutoSize=true};
    readonly Label info=new(){AutoSize=true,Text="Chọn tệp nguồn và đường dẫn đích mới. Không ghi đè.",MaximumSize=new(680,0)};
    readonly Button run=new(){Text="Chạy Stream",AutoSize=true};
    bool busy;
    internal StreamForm(){
        Text="-0+ TritLang Stream";Size=new(760,650);MinimumSize=new(620,520);StartPosition=FormStartPosition.CenterParent;BackColor=Color.FromArgb(5,19,39);ForeColor=Color.FromArgb(223,239,238);Font=new("Segoe UI",10);
        from.Items.AddRange(new object[]{"lines","csv","tsv"});from.SelectedIndex=0;
        format.Items.AddRange(new object[]{"text","json","geojson","markdown","yaml","cbor"});format.SelectedIndex=0;
        var p=new TableLayoutPanel{Dock=DockStyle.Fill,AutoScroll=true,ColumnCount=3,Padding=new(12)};p.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,155));p.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));p.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,95));Controls.Add(p);
        void Row(string name,Control value,Control? extra=null){int i=p.RowCount++;p.RowStyles.Add(new RowStyle(SizeType.AutoSize));p.Controls.Add(new Label{Text=name,AutoSize=true,Margin=new(3,8,3,3)},0,i);value.Dock=DockStyle.Fill;p.Controls.Add(value,1,i);if(extra!=null){extra.Dock=DockStyle.Fill;p.Controls.Add(extra,2,i);}}
        Button Browse(Action action){var b=new Button{Text="Chọn...",AutoSize=true,ForeColor=Color.Black};b.Click+=(_,_)=>action();return b;}
        Row("Tệp nguồn",input,Browse(()=>{using var d=new OpenFileDialog();if(d.ShowDialog()==DialogResult.OK)input.Text=d.FileName;}));
        Row("Tệp đích mới",output,Browse(()=>{using var d=new SaveFileDialog{OverwritePrompt=true,DefaultExt=(string?)format.SelectedItem,AddExtension=true};if(d.ShowDialog()==DialogResult.OK)output.Text=d.FileName;}));
        Row("Định dạng nguồn",from);Row("Định dạng xuất",format);Row("Tiêu đề",header);Row("Lọc chuỗi",filter);Row("Cột lọc (0 = dòng)",filterCol);Row("Hoa/thường",fold);Row("Thay chuỗi cũ",old);Row("Bằng chuỗi mới",replacement);Row("Cột thay thế",replaceCol);Row("Chọn cột (1,2,...)",select);Row("Cột số nguyên",ints);Row("Cột kinh độ",lon);Row("Cột vĩ độ",lat);
        run.ForeColor=Color.Black;run.Click+=async(_,_)=>await Run();Row("",run);Row("Trạng thái",info);
        FormClosing+=(_,e)=>{if(busy)e.Cancel=true;};
    }
    async Task Run(){
        if(busy)return;
        try{
            if(!File.Exists(input.Text)||string.IsNullOrWhiteSpace(output.Text))throw new Exception("Chọn tệp nguồn hợp lệ và tệp đích mới.");
            if(File.Exists(output.Text)||Directory.Exists(output.Text))throw new Exception("Tệp đích đã tồn tại; hãy chọn tên mới.");
            var target=Path.GetFullPath(output.Text);
            var args=new List<string>{"stream","--input",Path.GetFullPath(input.Text),"--output",target,"--from",(string)from.SelectedItem!,"--format",(string)format.SelectedItem!};
            if(header.Checked)args.Add("--header");if(fold.Checked)args.Add("--ignore-case");
            if(filter.Text.Length>0)args.AddRange(new[]{"--where",filterCol.Text,filter.Text});
            if(old.Text.Length>0)args.AddRange(new[]{"--replace",replaceCol.Text,old.Text,replacement.Text});
            if(select.Text.Length>0)args.AddRange(new[]{"--select",select.Text});
            if(ints.Text.Length>0)args.AddRange(new[]{"--int",ints.Text});
            if(((string)format.SelectedItem!)=="geojson")args.AddRange(new[]{"--geo",lon.Text,lat.Text});
            busy=true;run.Enabled=false;info.Text="Đang xử lý theo luồng; không nạp toàn bộ file vào RAM.";
            var r=await NativeRunner.ExecuteAsync(args);if(r.Code!=0)throw new Exception(r.Error);
            info.Text="Hoàn thành: "+new FileInfo(target).Length.ToString("N0")+" byte.";
        }catch(Exception e){info.Text="ERROR: "+e.Message;}
        finally{busy=false;run.Enabled=true;}
    }
}
