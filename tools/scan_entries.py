# Busca destinos probables de llamadas indirectas que no son inicio de función en funcmap.csv
# Uso: scan_entries.py recomp/funcmap.csv recomp/config.toml [ruta/SLES_507.53]
import struct, sys, re
elf=open(sys.argv[3] if len(sys.argv) > 3 else 'work/recomp/SLES_507.53','rb').read()
e_phoff=struct.unpack_from('<I',elf,0x1c)[0]
segs=[]
for i in range(struct.unpack_from('<H',elf,0x2c)[0]):
    t,o,v,_,fs,ms,_,_=struct.unpack_from('<8I',elf,e_phoff+i*32)
    if t==1 and fs: segs.append((v,o,fs))
CODE_LO,CODE_HI=0x100000,0x22314C
def rd(a):
    for v,o,fs in segs:
        if v<=a<v+fs: return struct.unpack_from('<I',elf,o+a-v)[0]
    return None
starts=set()
for l in open(sys.argv[1]).read().splitlines()[1:]:
    p=l.split(',')
    starts.add(int(p[1],16))
cfg=open(sys.argv[2]).read()
known=set(int(x,16) for x in re.findall(r'"0x([0-9A-Fa-f]+)"',cfg))
known|=set(int(x,16) for x in re.findall(r'@0x([0-9A-Fa-f]+)"',cfg))
def plausible(t):
    if not (CODE_LO<=t<CODE_HI) or t&3: return False
    w=rd(t)
    if w is None or w==0: return False
    prev=rd(t-8); prev2=rd(t-4)
    # inicio tras "jr ra" (+ hueco) o prólogo addiu sp,sp,-N
    is_prologue=(w>>16)==0x27bd and (w&0x8000)
    after_ret=any(rd(t-k)==0x03e00008 for k in (8,12,16,20,24))
    return is_prologue or after_ret
cands={}
# 1) palabras de 32 bits en todos los segmentos
for v,o,fs in segs:
    for off in range(0,fs-3,4):
        x=struct.unpack_from('<I',elf,o+off)[0]
        if CODE_LO<=x<CODE_HI and plausible(x): cands.setdefault(x,'data@%08x'%(v+off))
# 2) pares lui/addiu|ori en el código
v,o,fs=segs[0]
n=fs//4
W=struct.unpack_from('<%dI'%n,elf,o)
for i,w in enumerate(W):
    if (w>>26)==0xF:
        rt=(w>>16)&31; hi=(w&0xffff)<<16
        for j in range(i+1,min(n,i+10)):
            x=W[j]; op=x>>26
            if op in (9,0xD,0x19) and ((x>>21)&31)==rt:
                imm=x&0xffff
                a=(hi|imm) if op==0xD else (hi+((imm^0x8000)-0x8000))&0xffffffff
                if plausible(a): cands.setdefault(a,'code@%08x'%(v+4*j))
                break
new=sorted(t for t in cands if t not in starts and t not in known)
print(len(cands),'candidatos,',len(new),'nuevos', file=sys.stderr)
for t in new: print('0x%08X %s'%(t,cands[t]))
