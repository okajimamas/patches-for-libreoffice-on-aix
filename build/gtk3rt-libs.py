# Finds the libraries outside instdir and /usr that LibreOffice needs, and where they are
import os,re,subprocess
ROOT=os.environ['LO_ROOT']
P=ROOT+'/obj/instdir/program'; F=os.environ['DEPS_DIR']+'/lib'
dirs=[P,F,os.environ['LIBCXX_DIR']+'/lib','/opt/freeware/lib64','/opt/freeware/lib','/usr/lib']
dirs=[d for d in dirs if os.path.isdir(d)]
def imps(f,mem=None):
    o=subprocess.run(['/usr/bin/dump','-X64','-H',f],capture_output=True,text=True,errors='replace').stdout
    r=set(); bp=None; cur=None
    for l in o.splitlines():
        m=re.match(r'^(\S+?)(?:\[(.+)\])?:$',l.strip())
        if m and l.startswith('/'): cur=m[2]; continue
        w=l.split()
        if len(w)>=2 and w[0].isdigit():
            if w[0]=='0' and len(w)==2 and ('/' in w[1]): bp=w[1]; continue
            b=[x for x in w[1:] if not x.startswith('/') or x.endswith('.a')]
            if w[1].startswith('/') and len(w)>=3: r.add((w[1]+'/'+w[2],w[3] if len(w)>3 else ''))
            elif not w[1].startswith('0x'): r.add((w[1],w[2] if len(w)>2 else ''))
    return r,bp
need={}; seen=set(); todo=[os.path.join(P,f) for f in sorted(os.listdir(P)) if re.search(r'\.so(\.\d+)*$|\.bin$|\.a$|^oosplash$',f)]
bps={}
while todo:
    f=todo.pop()
    if f in seen: continue
    seen.add(f); r,bp=imps(f)
    if f.startswith(P): bps[bp]=bps.get(bp,0)+1
    for b,m in r:
        if b.startswith('/'): c=[b]
        else: c=[d+'/'+b for d in dirs]
        for x in c:
            if os.path.exists(x):
                if x.startswith('/usr/lib') or x.startswith('/lib'): need.setdefault('SYS '+x,set()).add(m)
                else:
                    if not x.startswith(P): need.setdefault(x,set()).add(m)
                    todo.append(x)
                break
        else: need.setdefault('MISSING '+b,set()).add(m+' <- '+os.path.basename(f))
for k in sorted(need): print(k,os.path.getsize(k)//1024 if k[0]=='/' else '',sorted(need[k])[:4])
for k,v in sorted(bps.items(),key=lambda x:-x[1])[:6]: print(v,k)
