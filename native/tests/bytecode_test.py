# SPDX-License-Identifier: GPL-3.0-only
import pathlib, subprocess, tempfile, sys, struct, random
exe=sys.argv[1]
def run(*a,ok=True):
 p=subprocess.run([exe,*map(str,a)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
 assert (p.returncode==0)==ok,(a,p.returncode,p.stderr)
 return p.stdout
with tempfile.TemporaryDirectory() as tmp:
 d=pathlib.Path(tmp);s=d/"code.trit";b=d/"code.tlbc";b2=d/"code2.tlbc"
 s.write_text('haml f(x){neub(x<=1){traz 1;}traz x*f(x-1);} dath n=0;laph i trogp zays(0,6){n=n+i;} xadb f(5); xadb n; xadb 0&&1/0; xadb 1||1/0; xadb @@"+++ ";'.replace('+++ ','+++'),encoding="utf-8")
 run("bily_zikr",s,b);run("compile",s,b2);assert b.read_bytes()==b2.read_bytes()
 assert run("civq_tra",b)==b"PASS TLBC/1\n"
 assert run("thuch_thi",b)==run(s)==b"120\n15\n0\n1\n26\n"
 dis=run("jaiz_mas",b);assert b"Call" in dis and b"ForNext" in dis and b"Jz" in dis and b"[26]" in dis
 run("compile",s,b,ok=False)
 data=b.read_bytes();assert data[:8]==b"TLBC\x01\x00\x00\x00"
 bad=d/"bad.tlbc"
 for v in [data[:3],data[:-1],data+b"x",b"XXXX"+data[4:],data[:4]+b"\x02"+data[5:],data[:8]+b"\xff"*4+data[12:]]:
  bad.write_bytes(v);run("verify",bad,ok=False);run("exec",bad,ok=False)
 # locate first instruction of entry, corrupt opcode and force stack underflow.
 pos=8;count=struct.unpack_from("<I",data,pos)[0];pos+=4
 for _ in range(count):
  n=struct.unpack_from("<I",data,pos)[0];pos+=4+n
 pos+=4+4
 n=struct.unpack_from("<I",data,pos)[0];pos+=4+4*n
 n=struct.unpack_from("<I",data,pos)[0];pos+=4+5*n
 pos+=4
 for op in [255,6]:
  v=bytearray(data);v[pos]=op;bad.write_bytes(v);run("verify",bad,ok=False)
 s.write_text('print unknown(1);',encoding="utf-8");run("compile",s,d/"unknown.tlbc",ok=False)
 s.write_text('while(1){}',encoding="utf-8");loop=d/"loop.tlbc";run("compile",s,loop);run("exec",loop,ok=False)
 (d/"data.csv").write_text("name,n\nA,3\nB,7\n",encoding="utf-8")
 s.write_text('let n=0;scan r in csv("data.csv"){if(NR>1){n=n+num(field(r,2));}} print n;',encoding="utf-8")
 f=d/"scan.tlbc";run("compile",s,f);run("exec",f,ok=False);assert run("exec",f,"--root",d)==b"10\n"
print("PASS TLBC deterministic compile, verifier rejection, VM loops/calls/scan and I/O capability")
