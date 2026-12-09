import re,sys
p=sys.argv[1]; b=sys.argv[2]
L=open(p,newline='').read().split('\r\n') if '\r\n' in open(p,newline='').read() else open(p).read().split('\n')
crlf='\r\n' in open(p,newline='').read()
out=[];n=0
for i,l in enumerate(L):
    m=re.match(r'echo 4a live A/B (S\d+), A-B-B-A>> T%sAB\\STEPS.TXT'%b,l)
    if m: out.append(r'if exist T%sAB\AB_%s\VXAB.LOG goto ab_%s'%(b,m.group(1),m.group(1))); n+=1
    if l==r'if exist T%sAB\STEPS.TXT del T%sAB\STEPS.TXT'%(b,b): l=r'echo run started>> T%sAB\STEPS.TXT'%b
    out.append(l)
    m=re.match(r'if exist VXAB.LOG copy VXAB.LOG T%sAB\\AB_(S\d+)\\VXAB.LOG >nul'%b,l)
    if m: out.append(':ab_'+m.group(1))
open(p,'w',newline='').write(('\r\n' if crlf else '\n').join(out))
print(n,'items, crlf',crlf)
