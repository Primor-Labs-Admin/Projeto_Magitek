"""Static field scene research, not a PPU emulator. Local ROM only."""
from studio_field import *
from collections import deque, Counter

def decode_2bpp(data):
    if len(data)!=16: raise ValueError('2bpp tile size')
    return [((data[y*2]>>(7-x))&1)|(((data[y*2+1]>>(7-x))&1)<<1) for y in range(8) for x in range(8)]

def bg3(b,p,ticks=0,counter=None,colors_override=None):
    layout,w,h,_=layer_layout(b,p,2)
    idx=(word(p,10)>>4)&63
    raw=decompress(b,0x268780,0x26cd60,idx,19,3,0x26cd60)
    from studio_animation import bg3_graphics
    raw=bg3_graphics(b,p,raw,ticks,counter)
    if len(raw)<64: raise ValueError('BG3 header')
    if p[25]>=48: raise ValueError('map palette')
    colors=[rgb(word(b,0x2dc480+p[25]*256+i*2)) for i in range(128)] if colors_override is None else colors_override
    if len(colors)!=128: raise ValueError("palette size")
    @lru_cache(None)
    def meta(n):
        t=n&63; pal=(raw[t]&0x1c)>>2
        if 64+(t+1)*64>len(raw): raise ValueError('BG3 graphics missing/animated')
        im=Image.new('RGBA',(16,16))
        for q in range(4):
            a=Image.new('RGBA',(8,8)); a.putdata([(*colors[pal*4+c],255 if c else 0) for c in decode_2bpp(raw[64+t*64+q*16:64+t*64+(q+1)*16])]); im.paste(a,(q%2*8,q//2*8))
        if n&64: im=im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if n&128: im=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        return im
    im=Image.new('RGBA',(w*16,h*16))
    for j,n in enumerate(layout): im.paste(meta(n),(j%w*16,j//w*16))
    return im

def composite(b,p,ticks=0):
    # Mode 1 static background priority only, zero scroll, no sprites or color math.
    layout,w,h,_=layer_layout(b,p,0); canvas=Image.new('RGBA',(w*16,h*16))
    errors=[]; planes={}
    for layer in (0,1):
        for high in (False,True):
            try: planes[layer,high]=render_layer(b,p,layer,high,ticks)[0]
            except ValueError as e: errors.append(f'BG{layer+1}: {e}')
    try: third=bg3(b,p,ticks)
    except ValueError as e: third=None;errors.append(f'BG3: {e}')
    if (0,False) not in planes or (0,True) not in planes: raise ValueError("BG1 composition unavailable: "+"; ".join(errors))
    order=[(1,False),(0,False),(1,True),(0,True)]
    if third is not None and not p[2]&128: canvas.alpha_composite(third.crop((0,0,*canvas.size)))
    for key in order:
        if key in planes: canvas.alpha_composite(planes[key].crop((0,0,*canvas.size)))
    if third is not None and p[2]&128: canvas.alpha_composite(third.crop((0,0,*canvas.size)))
    return canvas,third,errors

def graph(maps):
    ids={m['id'] for m in maps}; edges=[]
    for m in maps:
        for kind in ('short','long'):
            for r in m[kind]: edges.append(dict(source=m['id'],kind=kind,**r,target_in_catalog=r['target'] in ids))
    return {'nodes':sorted(ids),'edges':edges,'scope':'Raw directed entrances; no event flags or reachability guarantee.'}

def route(g,start,end):
    if start not in g['nodes'] or end not in g['nodes']: raise ValueError('unknown map')
    adj={i:[] for i in g['nodes']}
    for e in g['edges']:
        if e['target_in_catalog']: adj[e['source']].append(e['target'])
    q=deque([start]); prev={start:None}
    while q:
        i=q.popleft()
        if i==end:
            path=[]
            while i is not None: path.append(i);i=prev[i]
            return path[::-1]
        for n in adj[i]:
            if n not in prev: prev[n]=i;q.append(n)
    return None

def run_scene(b,out,ids,ticks=0):
    out.mkdir(parents=True,exist_ok=True);g=graph(map_records(b));(out/'map_graph.json').write_text(json.dumps(g));results=[]
    for i in ids:
        if not 0<=i<415: raise ValueError('map id')
        try:
            im,third,errors=composite(b,region(b,0x2d8f00+i*33,33),ticks);im.save(out/f'composite_{i:03x}.png');
            if third is not None: third.save(out/f'bg3_{i:03x}.png')
            results.append(dict(id=i,composite=True,bg3=third is not None,errors=errors))
        except ValueError as e: results.append(dict(id=i,composite=False,error=str(e)))
    return dict(ticks=ticks,nodes=len(g['nodes']),edges=len(g['edges']),external_edges=sum(not e['target_in_catalog'] for e in g['edges']),maps=results)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('rom',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--maps',nargs='+',type=lambda s:int(s,0),default=[0x12,0x13,0x27]);p.add_argument('--ticks',type=int,default=0);a=p.parse_args();print(json.dumps(run_scene(read_rom(a.rom),a.out,a.maps,a.ticks),indent=2))
