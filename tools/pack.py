# pack.py in.bin out.bin version : the scrambled format of the UV-K5 update programs
import sys
K=bytes.fromhex('4722c0525d574894b16060db6fe34c7cd84ad68b30ec25e04cd9007fbfe35405e93a976bb06e0cfbb11ae2c9c15647e9baf142b6675f0f96f7c93c841b26e14e3b6f66e6a06ab0bfc6a5703aba189e271a535b71b1941e18f2d6810222fd5a2891dbba5d64c6fe86839c501c730311d6af30f42c77b27dbb3f29285722d6928b')
d=open(sys.argv[1],'rb').read(); assert 0x2000<len(d)<=0xf000
v=('*'+sys.argv[3]).encode()[:16].ljust(16,b'\0')
p=bytes(b^K[i&127] for i,b in enumerate(d[:0x2000]+v+d[0x2000:])); c=0
for b in p:
    c^=b<<8
    for _ in range(8): c=(c<<1^0x1021 if c&0x8000 else c<<1)&0xffff
open(sys.argv[2],'wb').write(p+c.to_bytes(2,'little')); print(len(d),'of 61440 bytes')
