import re,json,sys
src=open('src/ajustes.c',encoding='utf-8').read().split('\n')
def corpo(a,b): return '\n'.join(src[a:b])
def lit(s):
    s=re.sub(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/',lambda m:m.group(0) if m.group(0)[0]=='"' else ' ',s,flags=re.S)
    out=[]
    for m in re.finditer(r'"(?:\\.|[^"\\])*"(?:\s*"(?:\\.|[^"\\])*")*',s):
        out.append(''.join(re.findall(r'"((?:\\.|[^"\\])*)"',m.group(0))))
    return out
i=next(k for k,l in enumerate(src) if l.startswith('static const char *ajudaOpcaoBase(int op) {'))
j=next(k for k in range(i,len(src)) if src[k]=='}')
t=[x for x in lit(corpo(i,j)) if len(x)>25]
tela=open('src/ajustes_ux_tela.inc',encoding='utf-8').read(); k=tela.index('SECAO_AJUDA[] = {'); t+=[x for x in lit(tela[k:tela.index('};',k)]) if len(x)>12]
t=list(dict.fromkeys(t))
open(sys.argv[1],'w',encoding='utf-8').write('\n'.join('"%s",'%x for x in t)+'\n'); print(len(t))
