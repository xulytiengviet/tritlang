# SPDX-License-Identifier: GPL-3.0-only
import subprocess, tempfile, pathlib, sys, json, struct, os
exe=sys.argv[1]
def run(*args,data=None,ok=True):
    p=subprocess.run([exe,"stream",*args],input=data,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    assert (p.returncode==0)==ok,(p.returncode,p.stderr,args)
    return p.stdout
# Independent decoder for exact subset emitted by native writer.
def decode(b):
    pos=0
    def item():
        nonlocal pos
        v=b[pos];pos+=1;m,n=v>>5,v&31
        if n==31:
            assert m==4
            a=[]
            while b[pos]!=255:a.append(item())
            pos+=1;return a
        if n>=24:
            k={24:1,25:2,26:4,27:8}[n];n=int.from_bytes(b[pos:pos+k],"big");pos+=k
        if m==0:return n
        if m==1:return -1-n
        if m==3:
            s=b[pos:pos+n].decode("utf-8");pos+=n;return s
        if m==5:return {item():item() for _ in range(n)}
        raise AssertionError(m)
    v=item();assert pos==len(b);return v
data='ten,tinh,diem,lon,lat\r\n"Nguyễn, An",BẾN TRE,8,106.375,10.235\r\n"Lê ""B""\nChi",Vĩnh Long,-2,105.9,10.2\r\n'.encode()
base=("--from","csv","--header","--int","3","--select","1,2,3")
expected=[{"ten":"Nguyễn, An","tinh":"BẾN TRE","diem":8},{"ten":'Lê "B"\nChi',"tinh":"Vĩnh Long","diem":-2}]
assert json.loads(run(*base,"--format","json",data=data))==expected
assert decode(run(*base,"--format","cbor",data=data))==expected
yaml=run(*base,"--format","yaml",data=data).decode()
assert [json.loads(x[2:]) for x in yaml.splitlines()]==expected
try:
    import yaml as y
except ImportError: pass
else: assert y.safe_load(yaml)==expected
geo=json.loads(run(*base,"--format","geojson","--geo","4","5",data=data))
assert geo["type"]=="FeatureCollection" and geo["features"][0]["geometry"]["coordinates"]==[106.375,10.235]
assert geo["features"][1]["properties"]==expected[1]
assert json.loads(run(*base,"--where","2","bến tre","--ignore-case","--replace","2","BẾN TRE","Bến Tre","--format","json",data=data))==[{"ten":"Nguyễn, An","tinh":"Bến Tre","diem":8}]
assert json.loads(run("--format","json","--glob","1","Vi?t*","--ignore-case",data="VIỆT NAM\nKhác\n".encode()))==[{"col1":"VIỆT NAM"}]
assert run("--format","text",data=b"a\nb\n")==b"a\nb\n"
assert run("--format","text",data="\uff21\n".encode())=="\uff21\n".encode()
assert json.loads(run("--format","json",data="a\u0085b\u2028c\n".encode()))==[{"col1":"a\u0085b\u2028c"}]
assert json.loads(run("--format","yaml",data="a\u0085b\u2028c\n".encode()).decode()[2:])=={"col1":"a\u0085b\u2028c"}
assert run("--format","markdown",data=b"a|<b>\n")==b"| col1 |\n| --- |\n| a&#124;&lt;b&gt; |\n"
assert run("--format","yaml",data=b"")==b"[]\n"
assert decode(run("--format","cbor",data=b""))==[]
assert json.loads(run("--from","tsv","--header","--format","json",data=b"a\tb\r\n1\t2\r\n"))==[{"a":"1","b":"2"}]
assert json.loads(run("--from","csv","--header","--format","json",data=b'\xef\xbb\xbf"a",b\n1,2\n'))==[{"a":"1","b":"2"}]
for bad in (b'\xff\n',b'\xc0\x80\n',b'a'*(1048577)+b'\n'):run(data=bad,ok=False)
for bad in (b'a,a\n1,2\n',b'a,b\n1\n',b'a,b\n"bad,1\n'):run("--from","csv","--header","--format","json",data=bad,ok=False)
run("--from","csv","--format","geojson","--geo","1","2",data=b"181,0\n",ok=False)
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);plan=root/"plan.tsv";plan.write_text("--from\tcsv\n--header\n--where\t2\tBẾN\n--select\t1,3\n--int\t3\n--format\tjson\n",encoding="utf-8")
    out=root/"report.json";run("--plan",str(plan),"--output",str(out),data=data);assert json.loads(out.read_bytes())==[{"ten":"Nguyễn, An","diem":8}]
    run("--output",str(out),data=b"x\n",ok=False);assert json.loads(out.read_bytes())[0]["diem"]==8
    bad=root/"bad.json";run("--from","csv","--format","json","--output",str(bad),data=b"a,b\n1\n",ok=False);assert not bad.exists()
    # 40 MiB input (> old 32 MiB aggregate cap), no output accumulation.
    big=root/"large.txt";block=b"test record\n"*8192
    with big.open("wb") as f:
        for _ in range(448):f.write(block)
    assert big.stat().st_size>32*1024*1024
    result=root/"large-out.txt";p=subprocess.run([exe,"stream","--input",str(big),"--output",str(result)],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    assert p.returncode==0,p.stderr
    assert result.stat().st_size==big.stat().st_size
    with big.open("rb") as a,result.open("rb") as b:
        while True:
            x=a.read(65536);y=b.read(65536);assert x==y
            if not x:break
print("PASS six formats, UTF-8, CSV/TSV, filter, replace, plan, and >32 MiB streaming")
