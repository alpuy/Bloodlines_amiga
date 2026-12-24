#!/bin/sh
# devadf.sh: ensambla test/devboot.s y lo pone en el arranque de build/dev.adf (disquete vacio del arnes)
cd "$(dirname "$0")/.." && mkdir -p build && m68k-linux-gnu-as -m68030 test/devboot.s -o build/devboot.o && m68k-linux-gnu-objcopy -O binary -j .text build/devboot.o build/devboot.bin && python3 - <<'P'
import struct
b=bytearray(open('build/devboot.bin','rb').read().ljust(1024,b'\0'));b[4:8]=bytes(4);s=0
for x in struct.unpack('>256I',b):
    s+=x
    if s>>32:s=(s&0xffffffff)+1
b[4:8]=struct.pack('>I',~s&0xffffffff)
open('build/dev.adf','wb').write(b+bytes(901120-1024))
P
