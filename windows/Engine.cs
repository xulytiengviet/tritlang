// SPDX-License-Identifier: GPL-3.0-only
using System.Globalization;
using System.Numerics;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace TritStudio;
internal static class Engine
{
    static readonly BigInteger Max = new(long.MaxValue);
    static readonly UTF8Encoding Utf8 = new(false, true);
    static readonly string[] Codes = " .- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. ----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----.".Trim().Split(' ');
    static readonly Dictionary<string,char> MorseMap = Codes.Select((c,i)=>(c,ch:"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[i])).ToDictionary(x=>x.c,x=>x.ch);
    static readonly Dictionary<string,(string Args,char Result)> Signatures = new()
    {
        ["text"]=("s",'s'),["morse"]=("s",'s'),["bt"]=("s",'i'),["digits"]=("i",'s'),
        ["trit"]=("i",'i'),["pack"]=("s",'i'),["unpack"]=("i",'s'),["ring27"]=("i",'i'),
        ["ring108"]=("i",'i'),["phase"]=("iii",'i'),["crt"]=("ii",'i'),["vec"]=("*",'v'),
        ["rotate"]=("vi",'v'),["dot"]=("vv",'i'),["activate"]=("i",'i')
    };
    internal static BigInteger Check(BigInteger x) => x < -Max || x > Max ? throw new Exception("Số nguyên vượt miền ±(2^63−1)") : x;
    static BigInteger Mod(BigInteger x, BigInteger m) => ((x % m) + m) % m;
    internal static string Digits(BigInteger x)
    {
        Check(x); if(x.IsZero)return "0"; var b=new StringBuilder();
        while(!x.IsZero){var t=Mod(x+1,3)-1;b.Insert(0,t.Sign<0?"-":t.Sign>0?"+":"0");x=(x-t)/3;}return b.ToString();
    }
    internal static BigInteger Bt(string s)
    {
        if(!Regex.IsMatch(s,@"\A[+0-]{1,41}\z"))throw new Exception("Literal tam phân: chỉ + 0 - (1–41 ký hiệu)");
        BigInteger n=0;foreach(char c in s)n=n*3+(c=='+'?1:c=='-'?-1:0);return Check(n);
    }
    static BigInteger Trit(BigInteger i)=>i < -1 || i > 1 ? throw new Exception("Trit phải là -1, 0 hoặc 1"):i;
    static string Morse(string s)
    {
        if(string.IsNullOrWhiteSpace(s))return "";
        return string.Join(" ",Regex.Split(s.Trim(),@" {2,}| */ *").Select(w=>string.Concat(Regex.Split(w,@"\s+").Select(c=>MorseMap.TryGetValue(c,out var ch)?ch:throw new Exception("Morse không hợp lệ: "+c)))));
    }
    internal static string Encode(string s)
    {
        if(s.Length>65536)throw new Exception("Nguồn tối đa 64 Ki ký tự");
        var bytes=Utf8.GetBytes(s);var b=new StringBuilder(bytes.Length*6);
        foreach(int v in bytes){int n=v;var a=new char[6];for(int j=5;j>=0;j--){a[j]="-0+"[n%3];n/=3;}b.Append(a);}
        return b.ToString();
    }
    internal static string Decode(string s)
    {
        if(s.Length>1179648)throw new Exception("Mã -0+ vượt giới hạn");
        if(s.Length%6!=0)throw new Exception("Mỗi byte cần đúng 6 ký hiệu -0+");
        var bytes=new byte[s.Length/6];
        for(int i=0;i<bytes.Length;i++){int n=0;for(int j=0;j<6;j++){int k="-0+".IndexOf(s[6*i+j]);if(k<0)throw new Exception("Chỉ chấp nhận -0+");n=n*3+k;}if(n>255)throw new Exception("Nhóm 6 trit vượt 255");bytes[i]=(byte)n;}
        var result=Utf8.GetString(bytes);if(result.Length>65536)throw new Exception("Nguồn quá dài");return result;
    }
    record Token(string Kind,string Value,int Line);
    internal record Inst(string Op,object? Arg,int Line);
    internal record ProgramIR(string Version,List<Inst> Instructions,Dictionary<string,string> Symbols);
    record Call(string Name,int N);
    static readonly Regex LexPattern=new(@"\G(?:\s+|//[^\n]*|""(?:\\.|[^""\\\n\r])*""|[0-9]+|[A-Za-z_][A-Za-z_0-9]*|[<>=;,+*/()-])",RegexOptions.CultureInvariant);
    static List<Token> Lex(string s)
    {
        if(s.Length>65536)throw new Exception("Nguồn tối đa 64 Ki ký tự");var t=new List<Token>();int p=0,line=1;
        while(p<s.Length){var m=LexPattern.Match(s,p);if(!m.Success||m.Index!=p)throw new Exception($"Dòng {line}: ký tự hoặc chuỗi không hợp lệ");var v=m.Value;int at=line;line+=v.Count(c=>c=='\n');p+=v.Length;if(char.IsWhiteSpace(v[0])||v.StartsWith("//",StringComparison.Ordinal))continue;
        var kind=v[0]=='"'?"str":char.IsAsciiDigit(v[0])?"num":char.IsAsciiLetter(v[0])||v[0]=='_'?"id":v;t.Add(new(kind,v,at));if(t.Count>8192)throw new Exception("Quá nhiều token");}
        t.Add(new("eof","",line));return t;
    }
    internal static ProgramIR Compile(string source)
    {
        var t=Lex(source);int p=0,depth=0;var ir=new List<Inst>();var symbols=new Dictionary<string,string>(StringComparer.Ordinal);
        Token Peek()=>t[p];Exception Err(string m)=>new($"Dòng {Peek().Line}: {m}");
        Token Take(string k){var a=Peek();if(a.Kind!=k)throw Err("Cần "+k+", gặp "+(a.Value==""?"EOF":a.Value));p++;return a;}
        bool Accept(string k){if(Peek().Kind!=k)return false;p++;return true;}
        void Emit(string op,object? arg,int line)=>ir.Add(new(op,arg,line));
        string Str(Token a){try{return JsonSerializer.Deserialize<string>(a.Value)??"";}catch(JsonException){throw new Exception($"Dòng {a.Line}: escape chuỗi sai");}}
        char Atom()
        {
            if(++depth>64)throw Err("Biểu thức lồng quá sâu");var a=Peek();char type;
            if(Accept("-")){type=Atom();if(type!='i')throw Err("Dấu âm cần số");Emit("NEG",null,a.Line);}
            else if(Accept("(")){type=Expr(0);Take(")");}
            else if(a.Kind=="num"){p++;Check(BigInteger.Parse(a.Value,CultureInfo.InvariantCulture));Emit("PUSH_INT",a.Value,a.Line);type='i';}
            else if(a.Kind=="str"){p++;Emit("PUSH_TEXT",Morse(Str(a)),a.Line);type='s';}
            else if(a.Kind=="id")
            {
                p++;
                if(Accept("("))
                {
                    if(!Signatures.TryGetValue(a.Value,out var f))throw Err("Hàm không tồn tại: "+a.Value);
                    var types=new StringBuilder();
                    if(Peek().Kind!=")")do{if(Peek().Kind=="str"){var s=Take("str");Emit("PUSH_TEXT",Str(s),s.Line);types.Append('s');}else types.Append(Expr(0));}while(Accept(","));
                    Take(")");string ts=types.ToString();
                    if(f.Args=="*"){if(ts.Length>256||ts.Any(c=>c!='i'))throw Err("vec cần 0..256 số nguyên");}else if(ts!=f.Args)throw Err("Sai kiểu hoặc số đối số: "+a.Value);
                    Emit("CALL",new Call(a.Value,ts.Length),a.Line);type=f.Result;
                }
                else{if(!symbols.TryGetValue(a.Value,out var st))throw Err("Biến chưa khai báo: "+a.Value);type=st[0];Emit("LOAD",a.Value,a.Line);}
            }else throw Err("Cần biểu thức");
            depth--;return type;
        }
        char Expr(int min)
        {
            char type=Atom();while(true){var a=Peek();int prec=a.Kind is "+" or "-"?1:a.Kind is "*" or "/"?2:0;if(prec==0||prec<min)break;p++;char b=Expr(prec+1);if(type!='i'||b!='i')throw Err("Phép toán cần hai số");Emit(a.Kind switch{"+"=>"ADD","-"=>"SUB","*"=>"MUL",_=>"DIV"},null,a.Line);type='i';}return type;
        }
        while(Peek().Kind!="eof")
        {
            var a=Peek();
            if(a.Kind=="id"&&a.Value=="let"){p++;string name=Take("id").Value;if(name=="let"||Signatures.ContainsKey(name))throw Err("Tên dành riêng");Take("=");string type=Expr(0).ToString();Take(";");if(symbols.TryGetValue(name,out var old)&&old!=type)throw Err("Không đổi kiểu biến");symbols[name]=type;Emit("STORE",name,a.Line);}
            else if(Accept("<")){Expr(0);Take(">");Take(";");Emit("PRINT",null,a.Line);}
            else throw Err("Cần let hoặc <biểu thức>;");
        }
        return new("tritir/0.1",ir,symbols);
    }
    static object Invoke(string name,object[] a)
    {
        BigInteger I(int i)=>(BigInteger)a[i];string S(int i)=>(string)a[i];BigInteger[] V(int i)=>(BigInteger[])a[i];
        switch(name)
        {
            case "text":return S(0);case "morse":return Morse(S(0));case "bt":return Bt(S(0));case "digits":return Digits(I(0));case "trit":return Trit(I(0));
            case "pack":if(S(0).Length!=3)throw new Exception("Tryte cần đúng 3 trit");return Bt(S(0))+13;
            case "unpack":if(I(0)<0||I(0)>26)throw new Exception("Base27: cần 0..26");return Digits(I(0)-13).PadLeft(3,'0');
            case "ring27":return Mod(I(0),27);case "ring108":return Mod(I(0),108);case "phase":return Mod(I(0)+I(1)+I(2),108);
            case "crt":if(I(0)<0||I(0)>3||I(1)<0||I(1)>26)throw new Exception("CRT: a=0..3, b=0..26");return Mod(81*I(0)+28*I(1),108);
            case "vec":return a.Cast<BigInteger>().ToArray();
            case "rotate":var v=V(0);if(v.Length==0)return v;int p=(int)Mod(I(1),v.Length);return v.Skip(p).Concat(v.Take(p)).ToArray();
            case "dot":var w=V(0);var x=V(1);if(w.Length!=x.Length)throw new Exception("TritNet: kích thước vector khác nhau");BigInteger z=0;for(int i=0;i<w.Length;i++)z+=Trit(w[i])*x[i];return Check(z);
            case "activate":return new BigInteger(I(0).Sign);
            default:throw new Exception("Hàm không hợp lệ");
        }
    }
    static string Format(object x)=>x is BigInteger[] v?"["+string.Join(", ",v.Select(n=>n.ToString(CultureInfo.InvariantCulture)))+"]":x is BigInteger n?n.ToString(CultureInfo.InvariantCulture):(string)x;
    internal static string Execute(ProgramIR program)
    {
        var stack=new List<object>();var vars=new Dictionary<string,object>();var output=new List<string>();int outputSize=0;
        object Pop(){var x=stack[^1];stack.RemoveAt(stack.Count-1);return x;}
        foreach(var i in program.Instructions)
        {
            try
            {
                switch(i.Op)
                {
                    case "PUSH_INT":stack.Add(Check(BigInteger.Parse((string)i.Arg!,CultureInfo.InvariantCulture)));break;
                    case "PUSH_TEXT":stack.Add(i.Arg!);break;
                    case "LOAD":stack.Add(vars[(string)i.Arg!]);break;
                    case "STORE":vars[(string)i.Arg!]=Pop();break;
                    case "PRINT":var s=Format(Pop());outputSize+=s.Length+1;if(outputSize>1048576)throw new Exception("Đầu ra vượt 1 Mi ký tự");output.Add(s);break;
                    case "NEG":stack.Add(Check(-(BigInteger)Pop()));break;
                    case "CALL":var c=(Call)i.Arg!;var a=stack.GetRange(stack.Count-c.N,c.N).ToArray();stack.RemoveRange(stack.Count-c.N,c.N);stack.Add(Invoke(c.Name,a));break;
                    default:var b=(BigInteger)Pop();var aa=(BigInteger)Pop();if(i.Op=="DIV"&&b.IsZero)throw new Exception("Chia cho 0");stack.Add(Check(i.Op switch{"ADD"=>aa+b,"SUB"=>aa-b,"MUL"=>aa*b,"DIV"=>aa/b,_=>throw new Exception("Opcode không hợp lệ")}));break;
                }
            }catch(Exception e){throw new Exception($"Dòng {i.Line}: {e.Message}",e);}
        }
        return string.Join("\n",output);
    }
    internal static string Run(string s)=>Execute(Compile(s));
    internal static string IR(string s)=>JsonSerializer.Serialize(Compile(s),new JsonSerializerOptions{PropertyNamingPolicy=JsonNamingPolicy.CamelCase,WriteIndented=true});
}
