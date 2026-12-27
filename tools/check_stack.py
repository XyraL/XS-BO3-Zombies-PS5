"""check_stack.py [menu.gscc]: follows the value stack through every path of every function. Exit 1 when
something is left over or missing."""
import sys,struct,collections,contextlib,io
import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import script_parts as o
c=o.c; b=o.b
PUSH='GetByte GetNegByte GetSignedByte GetShort GetUnsignedShort GetNegUnsignedShort GetNegShort GetInteger GetFloat GetString GetIString GetHash32 GetZero GetUndefined GetSelf GetLevel GetGame GetAnim GetFunction EvalLocalVariableCached EvalSelfFieldVariable EvalLevelFieldVariable VectorConstant GetVector GetTime GetEmptyArray EmptyArray EvalFieldVariable GetClasses GetWorld'.split()
E={k:(0,1) for k in PUSH}
E.update({k:(1,1) for k in 'IsDefined SizeOf BoolNot BoolComplement CastBool FirstArrayKey'.split()})
E.update({k:(2,1) for k in 'Plus Minus Multiply Divide Modulus ShiftLeft ShiftRight BitAnd BitOr BitXor Equal NotEqual SuperEqual SuperNotEqual LessThan GreaterThan LessThanOrEqualTo GreaterThanOrEqualTo EvalArray NextArrayKey VectorScale'.split()})
E.update({k:(1,0) for k in 'CastFieldObject SetVariableField DecTop Wait EvalArrayRef ClearArray'.split()}); E['Vector']=(3,1); E['EndOn']=(2,0); E['WaitTill']=(2,0)
E.update({k:(0,0) for k in 'SafeCreateLocalVariables CheckClearParams ClearParams EvalLocalVariableRefCached EvalFieldVariableRef ClearFieldVariable Inc Dec GetGameRef SetWaittillVariableFieldCached WaitTillFrameEnd Jump'.split()})
def flow(name):
    code=o.walk(name); at={x[0]:i for i,x in enumerate(code)}; s=o.fn[name]; bad=[]; depth={0:()}; todo=[0]; mx=0
    while todo:
        i=todo.pop(); st=list(depth[i]); q,v,op,a=code[i]; n=i+1; nxt=[]
        def pop(k):
            for _ in range(k):
                if not st: bad.append((hex(q),op,'takes from an empty stack')); return
                if st[-1]=='M': bad.append((hex(q),op,'takes a call marker'))
                st.pop()
        if op=='PreScriptCall': st.append('M')
        elif op in c.CALL or op.endswith('CallPointer') or op=='Notify':
            if op=='Notify': pop(2); k=None
            else: k=a[1] if op in c.CALL else a; pop((1 if 'Method' in op else 0)+(1 if 'Pointer' in op else 0))
            m=0
            while st and st[-1]!='M': st.pop(); m+=1
            if not st: bad.append((hex(q),op,'no marker'))
            else: st.pop()
            if k is not None and m!=k: bad.append((hex(q),op,'%d values on the stack, says %d'%(m,k)))
            if op!='Notify': st.append('v')
        elif op in('Return','End'):
            if op=='Return': pop(1)
            if st: bad.append((hex(q),op,'leaves %d'%len(st)))
            continue
        elif op in('JumpOnTrue','JumpOnFalse'): pop(1); nxt=[a]
        elif op in('JumpOnTrueExpr','JumpOnFalseExpr'): nxt=[(a,tuple(st))]; pop(1)
        elif op=='Jump': nxt=[a]; n=None
        elif op in E: pop(E[op][0]); st+=['v']*E[op][1]
        else: bad.append((hex(q),op,'kind not described')); return bad,mx
        mx=max(mx,len(st)); T=[]
        for j in nxt:
            t=j[0] if isinstance(j,tuple) else j; T.append((t-s+(t-s&1),j[1] if isinstance(j,tuple) else tuple(st)))
        if n is not None and n<len(code): T.append((code[n][0],tuple(st)))
        for t,x in T:
            if t not in at: bad.append((hex(q),op,'jump outside %x'%t)); continue
            k=at[t]
            if k not in depth: depth[k]=x; todo.append(k)
            elif depth[k]!=x: bad.append((hex(q),op,'different stack at %x: %d and %d'%(t,len(depth[k]),len(x))))
    return bad,mx
if __name__=='__main__':
    n=0; M=[]; K=collections.Counter()
    for f in o.fn:
        r,mx=flow(f); M.append((mx,f)); 
        if r: n+=1; K.update((x[1],x[2].split(':')[0]) for x in r); n<12 and print(f,r[:3])
    print(len(o.fn),'functions,',n,'with a problem',K.most_common(12)); print('deepest',sorted(M,reverse=True)[:4])
    sys.exit(bool(n))
