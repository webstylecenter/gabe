"""Read the supplied graphics and first sprite mapping, without running archive code."""
from pathlib import Path
import re, json, zipfile, sys
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path.home()/'Downloads/Sonic Source Code'
def unpack(s):
    data=iter(int(t,16) for t in re.findall(r'\$([\da-fA-F]+)',s))
    head=next(data)
    codes={}
    for b in data:
        if b==255: break
        if b>=128: color=b&15
        else: codes[format(next(data),'0%db'%(b&15))]=(1+(b>>4),color)
    bits=iter(''.join(f'{b:08b}' for b in data))
    out=[]
    while len(out)<(head&32767)*64:
        key=''
        while key not in codes and key!='111111': key+=next(bits)
        if key=='111111':
            n=int(''.join(next(bits) for _ in range(7)),2)
            count,col=1+(n>>4),n&15
        else: count,col=codes[key]
        out.extend([col]*count)
    if head&32768:
        for i in range(8,len(out)):out[i]^=out[i-8]
    return out
def pieces(s,game):
    rows=[]
    for line in s.splitlines():
        m=re.match(r'\s*'+(r'dc\.b' if game==1 else 'spno')+r'\s+(\$.*)',line,re.I)
        if m:
            a=m[1].split(';')[0].split(',')
            if len(a)==(5 if game==1 else 4):
                v=[int(x.strip()[1:].split('-')[0].split('+')[0],16) for x in a]
                rows.append([v[0],v[1],v[2]*256+v[3] if game==1 else v[2],v[-1]])
                continue
        if rows and line.strip():break
    return rows
def sprite(tiles,parts):
    pixels={}
    for y,size,k,x in reversed(parts):
        w,h=8*(1+((size>>2)&3)),8*(1+(size&3))
        for i in range(w):
            for j in range(h):
                a=w-1-i if k&2048 else i
                b=h-1-j if k&4096 else j
                ix=((k&2047)+(a//8)*(h//8)+b//8)*64+(b%8)*8+a%8
                if ix<len(tiles) and tiles[ix]:pixels[((x+128)%256+i,(y+128)%256+j)]=tiles[ix]
    xs,ys=zip(*pixels)
    return [''.join('%x'%pixels.get((i,j),0) for i in range(min(xs),max(xs)+1)) for j in range(min(ys),max(ys)+1)]
catalog={}
for game,ids in [(1,'kani hachi buta mogura fish aruma musi kamere yado bat usa brobo uni imo'),(2,'saru kani hitode kamaki yado sandcr kumo mole mukade pirani fly gamera hotal roll soraku')]:
    with zipfile.ZipFile(root/f'SONIC{game}.zip') as z:
        def read(f):return z.read(f).decode('latin1')
        for id in ids.split():
            try:
                if game==1:
                    cg=read('SONIC1/JPN/DATA/EMYCG.ASM').split('\n'+id+'cg:')[1].split('cg:')[0]
                    src='SONIC1/JPN/'+id.upper()+'.ASM'
                else:
                    cg=read('SONIC2/DATA/Y_'+id.upper()+'.CG')
                    src='SONIC2/Y_'+id.upper()+'.PRG'
                img=sprite(unpack(cg),pieces(read(src),game))
                print(game,id,len(img[0]),len(img))
                catalog[str(game)+id]=dict(src=src,rows=img)
            except Exception as e: print('Check',id,repr(e))
Path('Atelier/sprites.json').write_text(json.dumps(catalog))
