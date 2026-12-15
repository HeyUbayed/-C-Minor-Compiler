#!/usr/bin/env python3
"""Boundary checks for the minimum documented resource profile."""
import subprocess, tempfile
from pathlib import Path
BIN=Path(__file__).resolve().parents[1]/'build'/'cminorcc'

def invoke(src, td, name):
    p=Path(td)/name;p.write_text(src,encoding='ascii')
    try:r=subprocess.run([str(BIN),'--check',str(p)],capture_output=True,text=True,timeout=5)
    except subprocess.TimeoutExpired: return 124,'timeout'
    return r.returncode,r.stderr

def main():
    tests=[]
    # Exactly 64 direct locals in the function body.
    tests.append(('64 locals', 'int main(void){'+''.join(f'int v{i};' for i in range(64))+'return 0;}', True))
    tests.append(('65 locals', 'int main(void){'+''.join(f'int v{i};' for i in range(65))+'return 0;}', False))
    # A for-initializer declaration also consumes the enclosing block's local limit.
    tests.append(('64 locals including for initializer', 'int main(void){'+''.join(f'int v{i};' for i in range(63))+'for(int i=0;i<1;i=i+1){}return 0;}', True))
    tests.append(('65 locals including for initializer', 'int main(void){'+''.join(f'int v{i};' for i in range(64))+'for(int i=0;i<1;i=i+1){}return 0;}', False))
    # Root function block counts as nesting level one.
    tests.append(('16 block levels', 'int main(void){'+'{'*15+';'+'}'*15+'return 0;}', True))
    tests.append(('17 block levels', 'int main(void){'+'{'*16+';'+'}'*16+'return 0;}', False))
    tests.append(('16 expression levels', 'int main(void){return '+'('*16+'0'+')'*16+';}', True))
    tests.append(('17 expression levels', 'int main(void){return '+'('*17+'0'+')'*17+';}', False))
    # Six parameters and 32 distinct functions are accepted; one beyond is rejected.
    six='int f(int a,int b,int c,int d,int e,int f){return a;}int main(void){return f(1,2,3,4,5,6)-1;}'
    seven='int f(int a,int b,int c,int d,int e,int f,int g){return a;}int main(void){return 0;}'
    tests += [('6 parameters',six,True),('7 parameters',seven,False)]
    defs=''.join(f'int f{i}(void){{return 0;}}' for i in range(31))
    tests.append(('32 functions',defs+'int main(void){return f0();}',True))
    defs33=''.join(f'int f{i}(void){{return 0;}}' for i in range(32))
    tests.append(('33 functions',defs33+'int main(void){return 0;}',False))
    # Exactly 4,000 source tokens (EOF is an internal sentinel, not a source token).
    n=1996
    parts=['0']*n
    expr='+\n'.join('+'.join(parts[i:i+400]) for i in range(0,n,400))
    tests.append(('4000 tokens',f'int main(void){{return {expr};}}',True))
    tests.append(('4001 tokens',f'int main(void){{;return {expr};}}',False))
    # Maximum line length and one character over.
    tests.append(('2048-char line','//'+'x'*2046+'\nint main(void){return 0;}',True))
    tests.append(('2049-char line','//'+'x'*2047+'\nint main(void){return 0;}',False))
    # Exactly 32 KiB of source, spread over legal-length comment lines and a program line.
    prefix=('//'+'x'*2045+'\n')*15  # 2,048 bytes per line
    code='int main(void){return 0;} //'
    final=code+'x'*(2047-len(code))+'\n'
    exact=prefix+final
    assert len(exact.encode('ascii'))==32768
    tests.append(('32 KiB input',exact,True))
    tests.append(('32 KiB + 1 byte',exact+' ',False))
    failures=[]
    with tempfile.TemporaryDirectory(prefix='cminor-limits-') as td:
        for i,(name,src,valid) in enumerate(tests):
            rc,err=invoke(src,td,f'limit_{i}.cm')
            if (rc==0)!=valid: failures.append(f'{name}: expected valid={valid}, rc={rc}, {err.strip()}')
    print(f'Resource boundary checks: {len(tests)}')
    if failures: print('\n'.join(failures));return 1
    print('All resource boundary checks passed.')
    return 0
if __name__=='__main__':raise SystemExit(main())
