// SPDX-License-Identifier: GPL-3.0-only
export function createCore(){
  const MAX=9223372036854775807n;
  const fail=(m)=>{throw new Error(m)};
  const check=n=>{if(typeof n!=="bigint"||n < -MAX||n>MAX)fail("Số nguyên vượt miền ±(2^63−1)");return n};
  const mod=(n,m)=>((n%m)+m)%m;
  const alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  const codes=".- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. ----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----.".split(" ");
  const morseMap=new Map(codes.map((x,i)=>[x,alphabet[i]]));
  function morse(s){if(!s.trim())return "";return s.trim().split(/ {2,}| *\/ */).map(word=>word.split(/\s+/).map(c=>{if(!morseMap.has(c))fail("Morse không hợp lệ: "+c);return morseMap.get(c)}).join("")).join(" ")}
  function balanced(n){check(n);if(n===0n)return "0";let s="";while(n!==0n){let r=mod(n+1n,3n)-1n;s=({"-1":"-","0":"0","1":"+"})[String(r)]+s;n=(n-r)/3n}return s}
  function fromBT(s){if(!/^[+0-]{1,41}$/.test(s))fail("Literal tam phân: chỉ + 0 - (1–41 ký hiệu)");let n=0n;for(const c of s)n=n*3n+({"+":1n,"0":0n,"-":-1n})[c];return check(n)}
  const trit=n=>{if(n!==-1n&&n!==0n&&n!==1n)fail("Trit phải là -1, 0 hoặc 1");return n};
  function tryte(s){if(!/^[+0-]{3}$/.test(s))fail("Tryte cần đúng 3 trit");return fromBT(s)}
  const fmt=x=>Array.isArray(x)?"["+x.map(String).join(", ")+"]":String(x);
  const funcs={
    text:{args:["s"],out:"s",fn:x=>x},
    morse:{args:["s"],out:"s",fn:morse},
    bt:{args:["s"],out:"i",fn:fromBT},
    digits:{args:["i"],out:"s",fn:balanced},
    trit:{args:["i"],out:"i",fn:trit},
    pack:{args:["s"],out:"i",fn:x=>tryte(x)+13n},
    unpack:{args:["i"],out:"s",fn:x=>{if(x<0n||x>26n)fail("Base27: cần 0..26");return balanced(x-13n).padStart(3,"0")}},
    ring27:{args:["i"],out:"i",fn:x=>mod(x,27n)},
    ring108:{args:["i"],out:"i",fn:x=>mod(x,108n)},
    phase:{args:["i","i","i"],out:"i",fn:(x,p,k)=>mod(x+p+k,108n)},
    crt:{args:["i","i"],out:"i",fn:(a,b)=>{if(a<0n||a>3n||b<0n||b>26n)fail("CRT: a=0..3, b=0..26");return mod(81n*a+28n*b,108n)}},
    vec:{variadic:true,args:["i"],out:"v",fn:(...x)=>x},
    rotate:{args:["v","i"],out:"v",fn:(v,k)=>{if(!v.length)return [];let p=Number(mod(k,BigInt(v.length)));return v.slice(p).concat(v.slice(0,p))}},
    dot:{args:["v","v"],out:"i",fn:(w,x)=>{if(w.length!==x.length)fail("TritNet: kích thước vector khác nhau");return check(w.reduce((s,t,i)=>s+trit(t)*x[i],0n))}},
    activate:{args:["i"],out:"i",fn:x=>x<0n?-1n:x>0n?1n:0n}
  };
  function lex(src){
    if(typeof src!=="string"||src.length>65536)fail("Nguồn tối đa 64 Ki ký tự");
    const re=/\s+|\/\/[^\n]*|"(?:\\.|[^"\\\n\r])*"|[0-9]+|[A-Za-z_][A-Za-z_0-9]*|[<>=;,+*/()-]/y;
    let p=0,line=1,t=[];
    while(p<src.length){re.lastIndex=p;let m=re.exec(src);if(!m)fail("Dòng "+line+": ký tự hoặc chuỗi không hợp lệ");let v=m[0],at=line;line+=(v.match(/\n/g)||[]).length;p=re.lastIndex;if(/^\s|^\/\//.test(v))continue;let kind=v[0]==='"'?"str":/^\d/.test(v)?"num":/^[A-Za-z_]/.test(v)?"id":v;t.push({kind,v,line:at});if(t.length>8192)fail("Quá nhiều token")}
    return [...t,{kind:"eof",v:"",line}];
  }
  function compile(src){
    let t=lex(src),p=0,depth=0,ir=[],symbols=new Map();
    const peek=()=>t[p],err=m=>fail("Dòng "+peek().line+": "+m);
    const take=k=>{let a=peek();if(a.kind!==k)err("Cần "+k+", gặp "+(a.v||"EOF"));p++;return a};
    const accept=k=>peek().kind===k?(p++,true):false;
    const emit=(op,arg,line)=>ir.push({op,arg,line});
    function string(a){try{return JSON.parse(a.v)}catch{fail("Dòng "+a.line+": escape chuỗi sai")}}
    function atom(){
      if(++depth>64)err("Biểu thức lồng quá sâu");
      let a=peek(),type;
      if(accept("-")){type=atom();if(type!=="i")err("Dấu âm cần số");emit("NEG",null,a.line)}
      else if(accept("(")){type=expr(0);take(")")}
      else if(a.kind==="num"){p++;check(BigInt(a.v));emit("PUSH_INT",a.v,a.line);type="i"}
      else if(a.kind==="str"){p++;emit("PUSH_TEXT",morse(string(a)),a.line);type="s"}
      else if(a.kind==="id"){
        p++;
        if(accept("(")){
          let f=Object.hasOwn(funcs,a.v)?funcs[a.v]:null;if(!f)err("Hàm không tồn tại: "+a.v);
          let types=[];
          if(peek().kind!==")"){do{if(peek().kind==="str"){let s=take("str");emit("PUSH_TEXT",string(s),s.line);types.push("s")}else types.push(expr(0))}while(accept(","))}
          take(")");
          if(f.variadic){if(types.length>256||types.some(x=>x!=="i"))err("vec cần 0..256 số nguyên")}
          else if(types.join()!==f.args.join())err("Sai kiểu hoặc số đối số: "+a.v);
          emit("CALL",{name:a.v,n:types.length},a.line);type=f.out;
        }else{if(!symbols.has(a.v))err("Biến chưa khai báo: "+a.v);type=symbols.get(a.v);emit("LOAD",a.v,a.line)}
      }else err("Cần biểu thức");
      depth--;return type;
    }
    function expr(min){let type=atom();while(true){let a=peek(),prec=({"+":1,"-":1,"*":2,"/":2})[a.kind]||0;if(!prec||prec<min)break;p++;let b=expr(prec+1);if(type!=="i"||b!=="i")err("Phép toán cần hai số");emit(({"+":"ADD","-":"SUB","*":"MUL","/":"DIV"})[a.kind],null,a.line);type="i"}return type}
    while(peek().kind!=="eof"){
      let a=peek();
      if(a.kind==="id"&&a.v==="let"){p++;let name=take("id").v;if(name==="let"||Object.hasOwn(funcs,name))err("Tên dành riêng");take("=");let type=expr(0);take(";");if(symbols.has(name)&&symbols.get(name)!==type)err("Không đổi kiểu biến");symbols.set(name,type);emit("STORE",name,a.line)}
      else if(accept("<")){expr(0);take(">");take(";");emit("PRINT",null,a.line)}
      else err("Cần let hoặc <biểu thức>;");
    }
    return {version:"tritir/0.1",instructions:ir,symbols:Object.fromEntries(symbols)};
  }
  function execute(program){
    // Only execute IR produced by compile; no external IR loader.
    let stack=[],vars=new Map(),out=[];
    for(const {op,arg,line} of program.instructions){
      try{
        if(op==="PUSH_INT")stack.push(check(BigInt(arg)));
        else if(op==="PUSH_TEXT")stack.push(arg);
        else if(op==="LOAD")stack.push(vars.get(arg));
        else if(op==="STORE")vars.set(arg,stack.pop());
        else if(op==="PRINT")out.push(fmt(stack.pop()));
        else if(op==="NEG")stack.push(check(-stack.pop()));
        else if(op==="CALL"){let args=stack.splice(stack.length-arg.n,arg.n);stack.push(funcs[arg.name].fn(...args))}
        else {let b=stack.pop(),a=stack.pop();if(op==="DIV"&&b===0n)fail("Chia cho 0");let n=op==="ADD"?a+b:op==="SUB"?a-b:op==="MUL"?a*b:op==="DIV"?a/b:fail("Opcode không hợp lệ");stack.push(check(n))}
      }catch(e){fail("Dòng "+line+": "+e.message)}
    }
    return out.join("\n");
  }
  return {lex,compile,execute,balanced,fromBT,morse,run:src=>execute(compile(src))};
}
export const core=createCore();
