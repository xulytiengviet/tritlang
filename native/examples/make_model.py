# SPDX-License-Identifier: GPL-3.0-only
import struct,sys,pathlib
# Two rows [1,0,-1], [-1,1,0], fixed demo weights; not trained.
p=pathlib.Path(sys.argv[1])
with p.open("xb") as f:f.write(b"TLM1"+struct.pack("<II",2,3)+bytes([6,24]))
