"""ties.py <synth script> [args]: runs a synth_*.py with most of its random floats swapped for ones whose products lie
exactly half way between two floats (two odd 13-bit numbers), and for tiny ones. fmadds rounds twice (to double, then to
float); a body that rounds once then differs often."""
import random, runpy, struct, sys
import rec
R = random.Random(77)
old = rec.Call.wf
def odd(): return (4096 + 2 * R.randrange(2048) + 1) * R.choice([1, -1])
def wf(self, a, v):
    if v == v and abs(v) < 1e6 and round(v, 1) != v:
        k = R.random()
        if k < .25: v = R.choice([1e-20, -1e-20, 3e-17, -2e-18])
        elif k < .8: v = odd() / 8192.0 * (abs(v) > 1.5 and 64 or 1) if k < .75 else v
    old(self, a, v)
rec.Call.wf = wf
osave = rec.save
def save(path, calls):
    for c in calls:
        if R.random() < .8: c.set_fpr(1, (4096 + 2 * R.randrange(2048) + 1) / 524288.0)
    osave('ties_' + path, calls)
    print('ties_' + path, len(calls))
rec.save = save
sys.argv = sys.argv[1:]
runpy.run_path(sys.argv[0], run_name='__main__')
