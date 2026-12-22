#!/usr/bin/env python3
"""Translates the CAPL test module to C++ so it can run without CANoe.
Also enforces the CAPL rules that differ from C (see lint())."""
import re, sys, os
RES={'message','key','timer','signal','sysvar','pi','testfunction','unsigned','sizeof'}
TYPES=r'(?:const\s+)?(?:byte|int|long|dword|word|qword|int64|char|float|double|msTimer|ethernetPacket|ethernetPort)'
def strip(s):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'',
        lambda m:m[0] if m[0][0] in '"\'' else re.sub(r'[^\n]',' ',m[0]),s,flags=re.S)
def lint(name,s):
    err=[]
    nostr=re.sub(r'"(?:\\.|[^"\\])*"',lambda m:'"'+' '*(len(m[0])-2)+'"',s)
    ln=lambda p:nostr.count('\n',0,p)+1
    for m in re.finditer(r'\b[A-Za-z_]\w*',nostr):
        if m[0] in RES and not re.search(r'on\s+$',nostr[:m.start()][-6:]): err.append((ln(m.start()),'reserved word '+m[0]))
    for pat,t in [(r'for\s*\(\s*'+TYPES+r'\s','declaration in for header'),(r'\bstatic\b','static'),(r'->','arrow'),(r'[(,]\s*&\s*\w','address-of'),
                  (r'\w\[\d+\]\s*[,)]\s*[^;=]*\)\s*\n\{','sized array parameter'),(r'\?','ternary (allowed, but not used here)')]:
        for m in re.finditer(pat,nostr): err.append((ln(m.start()),t))
    # declarations must be the first statements of their block
    stack=[]; i=0; stmt=''
    for i,c in enumerate(nostr):
        if c=='{':
            if stmt.rstrip().endswith('='): stack.append('init'); continue
            if stack: stack[-1]='code' if stack[-1]!='vars' else 'vars'
            stack.append('vars' if stmt.strip()=='variables' else 'decl'); stmt=''
        elif c=='}':
            k=stack.pop()
            if k!='init': stmt=''
        elif c==';':
            t=stmt.strip()
            if stack and stack[-1] in('decl','code'):
                if re.match(TYPES+r'\s+[A-Za-z_]',t):
                    if stack[-1]=='code': err.append((ln(i),'declaration after statement: '+t))
                    m=re.search(r'=\s*(.*)$',t,re.S)
                    if m and not re.match(r'^[\s{}\w,x"-]*$',m[1]): err.append((ln(i),'computed initializer'))
                else: stack[-1]='code'
            stmt=''
        else: stmt+=c
    for l,t in err: print(f'{name}:{l}: CAPL rule: {t}',file=sys.stderr)
    return len(err)
def load(path,seen,out):
    if path in seen: return 0
    seen.add(path); s=strip(open(path,encoding='utf-8').read()); n=lint(os.path.basename(path),s)
    m=re.search(r'includes\s*\{(.*?)\}',s,re.S)
    for f in re.findall(r'#include\s+"([^"]+)"',m[1]): n+=load(os.path.join(os.path.dirname(path),f),seen,out)
    s=s[:m.start()]+s[m.end():]
    out.append((path,s)); return n
def conv(s):
    s=re.sub(r'\blong\b','capl_long',s); s=re.sub(r'\bint\b','capl_int',s); s=re.sub(r'\bmsTimer\b','MsTimer',s)
    s=re.sub(r'(?<![\w.])this\.','_this.',s)
    return s
out=[];n=load(sys.argv[1],set(),out)
if n: sys.exit(1)
glob='';funcs='';protos=[]
for p,s in out:
    i=re.search(r'\bvariables\s*\{',s); d=1; j=i.end()
    while d: d+={'{':1,'}':-1}.get(s[j],0); j+=1
    glob+=conv(s[i.end():j-1]); body=s[:i.start()]+s[j:]
    body=re.sub(r'\btestcase\s+(\w+)\s*\(\)\s*\{',r'void \1()\n{ TestCaseScope _tc("\1");',body)
    body=re.sub(r'\bon\s+timer\s+(\w+)',r'void on_timer_\1()',body)
    body=re.sub(r'\bon\s+ethernetPacket\s*\*',r'void on_ethernetPacket(ethernetPacket& _this)',body)
    # CAPL locals are static: initializers run once, values survive
    lines=body.split('\n');depth=0
    for k,l in enumerate(lines):
        if depth>0 and re.match(r'\s*'+TYPES+r'\s+[A-Za-z_]\w*\s*(\[[^;]*)?(,|;|=)',l): lines[k]=re.sub(r'^(\s*)',r'\1static ',l,count=1)
        elif depth>0 and re.match(r'\s*'+TYPES+r'\s+[A-Za-z_]\w*\[',l): lines[k]=re.sub(r'^(\s*)',r'\1static ',l,count=1)
        depth+=l.count('{')-l.count('}')
    body=conv('\n'.join(lines))
    protos+=[m[1]+';' for m in re.finditer(r'^((?:capl_int|capl_long|void|byte|dword)\s+\w+\s*\([^)]*\))\s*\n?\{',body,re.M)]
    funcs+=body
open(sys.argv[2],'w').write('#include "capl_shim.h"\n'+glob+'\n'+'\n'.join(protos)+'\n'+funcs)
