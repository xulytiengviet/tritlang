# SPDX-License-Identifier: GPL-3.0-only
import json, pathlib, subprocess, sys, tempfile, re
exe=sys.argv[1]
def run(*args,data=None):
    return subprocess.run([exe,*args],input=data,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
with tempfile.TemporaryDirectory() as t:
    p=pathlib.Path(t)/"cvn.trit"
    src='haml f(x){traz x+ @"+-0";} dath s=@@"+-0"; xadb f(s); print crt(2,5); // haml\n'
    p.write_bytes(src.encode())
    a=run("--maul","luly","hilf_mas",str(p))
    assert a.returncode==0,a.stderr
    assert b"\x1b[94mhaml" in a.stdout and b"\x1b[92mprint" in a.stdout and b"\x1b[93m@" in a.stdout and b"\x1b[97mf" in a.stdout,a.stdout
    assert re.sub(rb"\x1b\[[0-9;]*m",b"",a.stdout)==src.encode()
    b=run("hilf_mas",str(p));assert b.stdout==src.encode(),b.stdout
    c=run("--maul","luly",str(p));assert c.returncode==0 and c.stdout.replace(b"\r\n",b"\n")==b"25\n86\n",c
    p.write_text('xadb @"+x";',encoding="utf-8")
    e=run("--maul","luly",str(p));assert e.returncode and b"\x1b[91m" in e.stderr and not e.stdout,e
    e=run("--maul","kogy",str(p));assert e.returncode and b"\x1b[" not in e.stderr
    data="ten,so\nBến Tre,8\n".encode()
    q=run("--maul","luly","luzd","--ciwq","bagz","--tiwy_ded","--chonr","1","Bến","--sob_wyly","2","--zagr","json",data=data)
    assert q.returncode==0 and json.loads(q.stdout)==[{"ten":"Bến Tre","so":8}] and b"\x1b[" not in q.stdout,q
    b=run("--maul","luly","luzd","--ciwq","bagz","--zagr","cbor",data=b"x,y\n")
    assert b.returncode==0 and b.stdout.startswith(b"\x9f") and b.stdout.endswith(b"\xff") and b"\x1b[" not in b.stdout,b
    e=run("--maul","luly","luzd","--ciwq","bad",data=b"x\n");assert e.returncode and b"\x1b[91m" in e.stderr
print("PASS CVNSS CLI, ANSI palette, old syntax, trit literals, clean JSON/CBOR")
