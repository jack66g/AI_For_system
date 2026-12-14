# Acceptance lead: the journal check of the swap step of vm-accept.sh, taken
# out of the script itself, against four kinds of journal text.  The check
# passes on either lawful line of the design and fails on neither.
# usage: python -I -X utf8 accept/mk/vmaccept_swapcheck_selftest.py <Git Bash program>
#        (a bare "bash" on Windows may be another subsystem's)
import os
import sys
import subprocess
import tempfile

here = os.path.dirname(os.path.abspath(__file__))
script = os.path.join(here, '..', 'x1r2', 'v3-1', 'scripts', 'vm-accept.sh')
lines = open(script, encoding='utf-8').read().split('\n')

def function(first_line):
    start = next(i for i, line in enumerate(lines) if line == first_line)
    return '\n'.join(lines[start:next(i for i in range(start, len(lines)) if lines[i] == '}') + 1])


chk = function('chk() {')
start = next(i for i, l in enumerate(lines) if 'unit_journal > "$W/j-b2sw.log"' in l)
end = next(i for i in range(start, len(lines)) if lines[i].strip() == 'fi')
block = '\n'.join(lines[start:end + 1])
assert block.count('chk "') == 2, block

cases = {
    'changed': 'aik-automount: [watch] sr0 上换了介质：清掉「已弹出」标记',
    'removed': 'aik-automount: 设备 sr0 还在，介质已取走：清掉「已弹出」标记',
    'neither': 'aik-automount: [watch] 设备 sr0 上没有文件系统（空光驱、介质取走或非数据分区）：等介质',
    'both': 'aik-automount: [watch] sr0 上换了介质：清掉「已弹出」标记\n'
            'aik-automount: 设备 sr0 还在，介质已取走：清掉「已弹出」标记',
}
want = {'changed': ('换了介质', True), 'removed': ('介质已取走', True), 'neither': ('介质已取走', False), 'both': ('换了介质', True)}
ok = True
with tempfile.TemporaryDirectory() as tmp:
    for name, text in cases.items():
        work = os.path.join(tmp, name)
        os.mkdir(work)
        # the block starts by writing the unit's journal into its own file, so
        # the fixture stands beside it and unit_journal prints the fixture
        fixture = os.path.join(work, 'j-fixture.log')
        with open(fixture, 'w', encoding='utf-8', newline='\n') as handle:
            handle.write(text + '\n')
        harness = ('%s\npass() { echo "PASS: $*"; }\nfail() { echo "FAIL: $*"; }\nW="$1"\nFIXTURE="$2"\n'
                   'unit_journal() { cat "$FIXTURE"; }\n%s\n' % (chk, block))
        path = os.path.join(tmp, name + '.sh')
        with open(path, 'w', encoding='utf-8', newline='\n') as handle:
            handle.write(harness)
        run = subprocess.run([sys.argv[1], path, work, fixture], capture_output=True)
        out = run.stdout.decode('utf-8', 'replace')
        rows = [row for row in out.strip().split('\n') if row]
        if len(rows) != 1:
            ok = False
            print('  BAD   %-8s rc=%d rows=%d %s' % (name, run.returncode, len(rows), run.stderr.decode('utf-8', 'replace')[:200]))
            continue
        line = rows[0]
        good = line.startswith('PASS' if want[name][1] else 'FAIL') and want[name][0] in line
        if run.stderr.strip():
            good = False
            line = line + '  [stderr: ' + run.stderr.decode('utf-8', 'replace').strip()[:120] + ']'
        ok = ok and good
        print('  %s  %-8s %s' % ('ok  ' if good else 'BAD ', name, line[:110]))
print('RESULT: %s' % ('all four as intended' if ok else 'NOT as intended'))
raise SystemExit(0 if ok else 1)
