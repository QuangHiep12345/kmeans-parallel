"""Reproduce the supplemental measurements in a fresh directory."""
from pathlib import Path
import csv, os, subprocess, sys, time, platform, hashlib
from datetime import datetime

root = Path(__file__).resolve().parents[2]
out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True,exist_ok=False)
os.environ['OMP_DYNAMIC']='FALSE'
os.environ['PYTHONIOENCODING']='utf-8'
def execute(*args,log=None):
    with (out/'commands.txt').open('a',encoding='utf8') as fp:
        print(datetime.now().isoformat(), subprocess.list2cmdline(list(map(str,args))),file=fp)
    with (out/(log or 'run.log')).open('ab') as fp:
        start=time.perf_counter()
        subprocess.run(args,cwd=root,stdout=fp,stderr=subprocess.STDOUT,check=True)
        return time.perf_counter()-start

build=root/'build'
with (out/'env.txt').open('x') as f:
    print(datetime.now().astimezone(),platform.platform(),platform.processor(),os.cpu_count(),file=f)
    print('OMP_DYNAMIC=FALSE; seed=42; repeats=5; warmups=1; static; chunk=0',file=f)
    for name in ('kmeans','dot_bench'):
        print(name, hashlib.sha256((build/(name+'.exe')).read_bytes()).hexdigest(),file=f)
execute('ctest','--test-dir',build,'-V','--no-tests=error',log='ctest.log')
execute(sys.executable,'tests/test_plot.py','-v',log='plot.log')
execute(sys.executable,'tests/compare_sklearn.py',log='sklearn.log')
for sub in ['convergence','dot/staging','dot/warmup']:
    (out/sub).mkdir(parents=True)
for r in range(6):
    for ini in ['random','kpp']:
        for v,p in [('seq',1),('local',4)]:
            path=out/'convergence'/('raw_kmeans.csv' if r else 'warmup.csv')
            execute(build/'kmeans.exe','--n','100000','--d','16','--k','16','--variant',v,'--init',ini,
                '--threads',str(p),'--tol','1e-8','--max-iter','300','--schedule','static','--chunk','0',
                '--seed','42','--run-id',str(max(1,r)),'--out',path)
    print('convergence',r,flush=True)
with (out/'dot/dot_total.csv').open('x',newline='') as fp:
    writer=csv.writer(fp)
    writer.writerow(['n','threads','run','process_s'])
    for r in range(6):
        for n in (5000000,10000000,20000000):
            for p in (1,2,4,8):
                path=out/'dot'/('staging' if r else 'warmup')/f'dot_{n}_{p}.csv'
                duration=execute(build/'dot_bench.exe','--size',str(n),'--threads',str(p),'--seed','42',
                                 '--run-id',str(max(1,r)),'--out',path)
                if r:
                    writer.writerow([n,p,r,duration])
                    fp.flush()
        print('dot',r,flush=True)
for sub in ('convergence','dot'):
    execute(sys.executable,'scripts/plot.py','--input-dir',out/sub,'--output-dir',out/sub/'analysis',log=sub+'.log')
