# usage: obja-find.py "regex" [minAnim] [n] [name|all]
import pickle, re, sys, os
B = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets-src', 'meta')
r = pickle.load(open(B + '/obja.pkl', 'rb')); rx = re.compile(sys.argv[1], re.I); an = int(sys.argv[2]) if len(sys.argv) > 2 else 0; n = int(sys.argv[3]) if len(sys.argv) > 3 else 40
where = sys.argv[4] if len(sys.argv) > 4 else 'all'
h = [x for x in r if x[4] in ('by', 'cc0') and x[7] >= an and rx.search(x[1] if where == 'name' else x[1] + ' ' + x[2])]
h.sort(key=lambda x: -x[5])
sys.stdout.reconfigure(encoding='utf8')
print(len(h), 'hits')
for x in h[:n]: print(x[0], '|', x[1][:50], '|', x[4], '| L', x[5], '| A', x[7], '| F', x[8] // 1000, 'k | T', x[11], '|', x[12] // 1048576, 'MB |', x[9], '|', x[13], '|', x[2][:90])
