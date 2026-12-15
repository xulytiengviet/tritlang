# SPDX-License-Identifier: GPL-3.0-only
import argparse, pathlib, tempfile, subprocess, time, shutil, os
p=argparse.ArgumentParser();p.add_argument("exe");p.add_argument("--mib",type=int,default=128);args=p.parse_args()
if not 1<=args.mib<=10240:raise SystemExit("mib must be 1..10240")
exe=str(pathlib.Path(args.exe).resolve());target=args.mib*1024*1024
line="Việt Nam\tBến Tre\t123\n".encode();block=line*32768
with tempfile.TemporaryDirectory() as temp:
    folder=pathlib.Path(temp);src=folder/"input.txt";dst=folder/"output.txt"
    if shutil.disk_usage(folder).free<target*2+len(block)*2:raise SystemExit("Not enough disk")
    with src.open("wb") as f:
        for _ in range((target+len(block)-1)//len(block)):f.write(block)
    cmd=[exe,"stream","--input",str(src),"--where","1","Việt Nam","--output",str(dst)]
    if os.name=="posix" and pathlib.Path("/usr/bin/time").is_file() and __import__("sys").platform.startswith("linux"):
        cmd=["/usr/bin/time","-f","Peak RSS: %M KiB",*cmd]
    start=time.perf_counter();subprocess.run(cmd,check=True);elapsed=time.perf_counter()-start
    n=src.stat().st_size
    print(f"Input: {n} bytes; output: {dst.stat().st_size} bytes; time: {elapsed:.3f} s; input rate: {n/1048576/elapsed:.2f} MiB/s")
