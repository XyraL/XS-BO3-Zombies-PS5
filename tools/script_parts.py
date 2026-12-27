"""What do the crashing functions use that the functions proven on the PS5 never used?"""
import sys,re,glob,struct,collections
import os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','')
sys.path.insert(0,R+'tools'); sys.dont_write_bytecode=True
import check_script as c
ops,game=c.load(); b=open(sys.argv[1] if len(sys.argv)>1 else R+'out/menu.gscc','rb').read(); H=c.H;u32=c.u32
names={}; calls=collections.defaultdict(set); fields=None
for f in glob.glob(R+'menu/**/*.gsc',recursive=True):
    for w in set(re.findall(r'[A-Za-z_]\w*',open(f,encoding='utf-8').read())): names[H(w)]=w.lower()
ex,im=u32(b,0x20),u32(b,0x24); nst,nex,nim=struct.unpack_from('<HHH',b,0x38)
rows=[struct.unpack_from('<IIIIBB',b,ex+20*i) for i in range(nex)]; fn={names.get(r[2]):r[1] for r in rows}; starts=sorted(r[1] for r in rows)+[u32(b,0x14)+u32(b,0x30)]
imp={}; p=im
for _ in range(nim):
    f,ns,n,par,fl=struct.unpack_from('<IIHBB',b,p); p+=12
    for _ in range(n): imp[u32(b,p)]=(names.get(f),par,fl&15); p+=4
def walk(name):
    s=fn[name]; e=starts[starts.index(s)+1]; p=s; out=[]; jumps=[]; last=None
    while p+1<e:
        p+=p&1; q=p; v=c.u16(b,p); o=ops.get(v)
        if o is None or last=='End' and not any(j>=p for j in jumps): break
        p+=2; last=o; arg=None
        if o=='SafeCreateLocalVariables':
            arg=b[p]; p+=1
            for _ in range(arg): p=(p+3)&~3; p+=5
        elif o in c.U4: p=(p+3)&~3; p+=4
        elif o in c.U1: arg=b[p]; p+=1
        elif o in c.U2:
            p=(p+1)&~1; d=struct.unpack_from('<h',b,p)[0]; p+=2
            if 'Jump' in o: jumps.append(p+d); arg=p+d
        elif o in c.CALL or o=='GetFunction': arg=imp.get(q); p+=1 if o in c.CALL else 0; p=(p+7)&~7; p+=8
        elif o=='GetVector': p=(p+3)&~3; p+=12
        out.append((q-s,v,o,arg))
    return out
def reach(roots,stop=()):
    seen=set(); todo=list(roots)
    while todo:
        n=todo.pop()
        if n in seen or n in stop or n not in fn: continue
        seen.add(n)
        for _,_,o,a in walk(n):
            if isinstance(a,tuple) and o!='GetFunction': todo.append(a[0])
    return seen
def uses(fs):
    U=collections.defaultdict(set)
    for f in fs:
        for _,v,o,a in walk(f):
            U['op %s %04x'%(o,v)].add(f); U['kind '+o].add(f)
            if isinstance(a,tuple) and a[0] not in fn: U['call %s (%d values)'%(a[0],a[1])].add(f)
    return U
if __name__=='__main__':
    bad=['menutheme','smoothrainbowtheme','menudesign','menucredits','menucreditsstart','creditsfadein','credits_delete']
    good=reach(['onplayerspawned','menumonitor','openmenu1','drawtext','scrollingsystem','closemenu1','setmenuinstructions','menuinstructionsdisplay','rgbfade','loadmenuvars'],bad+['givetheplayerloadout'])
    G=uses(good); print(len(good),'functions proven to run (statically reachable)')
    for r in bad:
        fs=reach([r])-good; U=uses(fs); print('\n==',r,'| new functions:',sorted(fs)); print('   only here:',sorted(k for k in U if k not in G))
    M=collections.Counter()
    for f in fn:
        for _,_,o,a in walk(f):
            if isinstance(a,tuple) and a[0]=='array': M[(a[1],f)]+=1
    print('\nbiggest Array calls',sorted(M,reverse=True)[:14]); print('array in the game',[(k,v) for k,v in list(game['c'].items())+list(game['e'].items()) if k[0]==H('array')][:4], H('array') in game['p'])
