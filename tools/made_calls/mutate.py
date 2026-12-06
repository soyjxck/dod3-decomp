"""mutate.py <address> <mutations> [<file.rec>]: each mutation (a line 'old ===> new' of the file <mutations>) is put in
the function's source, try.py is run, and the source is put back. Says which planted bugs the check noticed. With a
file of made calls, 300 changed calls a run, else 4,000."""
import subprocess
import sys
import glob
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
addr = sys.argv[1].upper().zfill(8)
src = glob.glob(os.path.join(ROOT, 'src', 'fn', '%s_*.cpp' % addr))[0]
text = open(src, encoding='utf-8', newline='').read()
muts = [l.rstrip('\n').split(' ===> ') for l in open(sys.argv[2], encoding='utf-8') if ' ===> ' in l]
try:
    for old, new in muts:
        if old not in text:
            print('NOT FOUND:', old)
            continue
        open(src, 'w', encoding='utf-8', newline='').write(text.replace(old, new, 1))
        r = subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'try.py'), addr, '--fuzz', '300' if len(sys.argv) > 3 else '4000', '--bench', '1'] + (['--rec', os.path.abspath(sys.argv[3])] if len(sys.argv) > 3 else []),
                           capture_output=True, text=True)
        same = [l for l in r.stdout.splitlines() if l.startswith('same:') or l.startswith('made calls')]
        d1 = any(' different: 0' not in l and ', 0 different' not in l for l in same); print('%-9s %-60s -> %-50s %s' % ('noticed' if d1 else 'MISSED', old[:60], new[:50], ' / '.join(same)[:140]), flush=True)
        if 'did not compile' in r.stdout:
            print(r.stdout[-600:])
finally:
    open(src, 'w', encoding='utf-8', newline='').write(text)
