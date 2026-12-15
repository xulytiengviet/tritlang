# SPDX-License-Identifier: GPL-3.0-only
import pathlib, tempfile, subprocess, sys, json, shutil, os
exe=str(pathlib.Path(sys.argv[1]).resolve())
def run(*args,ok=True):
 p=subprocess.run([exe,*map(str,args)],capture_output=True)
 assert (p.returncode==0)==ok,(args,p.stderr)
 return p.stdout
with tempfile.TemporaryDirectory() as t:
 d=pathlib.Path(t);s=d/"f.trit";b=d/"f.tlbc";s.write_text("haml f(a,b){traz (a+b)*2+3*4;}",encoding="utf-8");run("compile",s,b)
 for target in ["ir","c","cpp","asm","wasm"]:
  run("codegen",b,target,d/("f."+target))
 assert b"TSSA/1 checked-i32" in (d/"f.ir").read_bytes()
 assert b"const 12" in (d/"f.ir").read_bytes()
 assert (d/"f.wasm").read_bytes()[:8]==b"\x00asm\x01\x00\x00\x00"
 if sys.platform.startswith("linux") and shutil.which("cc") and os.uname().machine=="x86_64":
  harness=d/"h.c";harness.write_text('#include <stdint.h>\nextern int64_t tl_aot(int32_t,int32_t);\nint main(void){return !(tl_aot(3,4)==26 && tl_aot(2147483647,1)==INT64_MIN && tl_aot(-2147483647-1,0)==INT64_MIN);}\n')
  for ext in ["c","cpp","asm"]:
   obj=d/"f.o";cmd=["c++" if ext=="cpp" else "cc","-c","-x",{"c":"c","cpp":"c++","asm":"assembler"}[ext],str(d/("f."+ext)),"-o",str(obj)]
   subprocess.run(cmd,check=True);subprocess.run(["cc",str(harness),str(obj),"-o",str(d/"test")],check=True);subprocess.run([str(d/"test")],check=True)
 if shutil.which("node"):
  subprocess.run(["node","-e","const fs=require('fs');(async()=>{const x=(await WebAssembly.instantiate(fs.readFileSync(process.argv[1]))).instance.exports.tl_aot;if(x(3,4)!==26n||x(2147483647,1)!==-(1n<<63n)||x(-2147483648,0)!==-(1n<<63n))process.exit(1)})().catch(e=>{console.error(e);process.exit(1)})",str(d/"f.wasm")],check=True)
 s.write_text("let a=0;\nfor i in range(0,3){a=a+i;}\nprint a;\n",encoding="utf-8");v=d/"v.tlbc";run("compile",s,v)
 p=json.loads(run("profile",v));assert p["status"]=="completed" and p["opcode_counts"]["Print"]==1 and p["retained_peak_bytes"]>0
 p=json.loads(run("trace",v,3));assert p["status"]=="breakpoint" and p["opcode_counts"]["Print"]==0 and p["trace"]
 run("codegen",v,"c",d/"bad.c",ok=False)
 s.write_text('let s="x"; for i in range(0,19){s=s+s;} '+''.join('let v'+str(j)+'=s;' for j in range(140)),encoding="utf-8");q=d/"quota.tlbc";run("compile",s,q);run("exec",q,ok=False)
 model=d/"demo.tlm";model.write_bytes(b"TLM1"+bytes([2,0,0,0,3,0,0,0,6,24]));assert json.loads(run("model",model))["rows"]==2;assert json.loads(run("model",model,"5,3,2"))==[3,-2];run("model",model,"1,2",ok=False)
print("PASS scalar SSA, C/C++/ASM/WASM emitters, profile, trace and model")
