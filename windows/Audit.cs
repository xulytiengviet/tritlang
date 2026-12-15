// SPDX-License-Identifier: GPL-3.0-only
using System.Numerics;
using System.Runtime.InteropServices;
namespace TritStudio;
internal static class Audit
{
    internal static string Run()
    {
        int n=0;void Eq(object a,object b){if(!Equals(a,b))throw new Exception($"Audit: {a} != {b}");n++;}
        void Bad(string s){bool rejected=false;try{Engine.Run(s);}catch{rejected=true;}Eq(rejected,true);}
        Eq(Engine.Run("<\".... . .-.. .-.. ---\">;"),"HELLO");
        Eq(Engine.Run("<text(\"Xin chào Việt Nam\")>;"),"Xin chào Việt Nam");
        Eq(Engine.Run("let a=5+3; let b=a*2; let c=b-4; <c/2>;"),"6");
        Eq(Engine.Run("<2+3*4>; <(2+3)*4>; <-7/2>;"),"14\n20\n-3");
        Eq(Engine.Run("<bt(\"+-0\")>; <digits(-6)>;"),"6\n-+0");
        Eq(Engine.Run("<ring27(-1)>; <ring108(-1)>; <phase(107,1,1)>;"),"26\n107\n1");
        Eq(Engine.Run("<dot(vec(1,0,-1),vec(5,3,2))>; <activate(-8)>; <rotate(vec(1,2,3),-1)>;"),"3\n-1\n[3, 1, 2]");
        Eq(Engine.Run("<morse(\"... --- ... / .----\")>;"),"SOS 1");
        for(int i=-1000;i<=1000;i++)Eq(Engine.Bt(Engine.Digits(i)),new BigInteger(i));
        for(int i=0;i<27;i++)Eq(Engine.Run($"<pack(unpack({i}))>;"),i.ToString());
        for(int a=0;a<4;a++)for(int b=0;b<27;b++){int v=int.Parse(Engine.Run($"<crt({a},{b})>;"));Eq(v%4,a);Eq(v%27,b);}
        foreach(var s in new[]{"<x>;","let x=1; let x=text(\"a\");","<1/0>;","<trit(2)>;","<pack(\"++\")>;","<unpack(27)>;","<dot(vec(2),vec(3))>;","<dot(vec(1),vec())>;","<bt(\"bad\")>;","<\"........\">;","<text(\"x\")+1>;","<foo(1)>;","<9223372036854775807+1>;","<1","<vec(\"x\")>;","<crt(4,1)>;","<constructor(1)>;"})Bad(s);
        foreach(var s in new[]{"","ABC","Tiếng Việt","<bt(\"+-0\")>;","🙂","a\r\nb"}){var e=Engine.Encode(s);Eq(e.All(c=>"-0+".Contains(c)),true);Eq(Engine.Decode(e),s);}
        foreach(var e in new[]{"-","++++++","------x-----","++----"}){bool rejected=false;try{Engine.Decode(e);}catch{rejected=true;}Eq(rejected,true);}
        Eq(Engine.Run("<dot(vec(1,1,-1),vec(9223372036854775807,1,1))>;"),"9223372036854775807");
        Eq(Engine.Bt(Engine.Digits(long.MaxValue)),new BigInteger(long.MaxValue));
        Eq(Engine.Bt(Engine.Digits(-long.MaxValue)),new BigInteger(-long.MaxValue));
        Eq(Engine.IR("<42>;").Contains("PUSH_INT"),true);
        return $"PASS {n} assertions\n{RuntimeInformation.OSDescription}\nProcess: {RuntimeInformation.ProcessArchitecture}";
    }
}
