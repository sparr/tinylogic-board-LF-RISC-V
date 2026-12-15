#!/usr/bin/env python3
"""Map a module onto several candidate gate libraries with Yosys and ABC, and report gates, wires (gate input
pins), and CMOS transistors for each. Each library is mapped twice: costed per gate (parts to place) and per
transistor. Default: the whole course core, rtl/lf_core.v; `control`
maps only its one-off control logic (rtl/lf_control.v). Writes libs/ and out/ beside this script.
usage: YOSYS=<yosys binary> python3 -I compare_libs.py [control]"""
import glob, os, re, shutil, subprocess, sys

# name: (genlib function, CMOS transistors, pins)
G = {
    'NOT': ('Y=!A;', 2, 'A'), 'NAND': ('Y=!(A*B);', 4, 'AB'), 'NOR': ('Y=!(A+B);', 4, 'AB'),
    'AND': ('Y=A*B;', 6, 'AB'), 'OR': ('Y=A+B;', 6, 'AB'),
    'XOR': ('Y=A*!B+!A*B;', 12, 'AB'), 'XNOR': ('Y=A*B+!A*!B;', 12, 'AB'),
    'NAND3': ('Y=!(A*B*C);', 6, 'ABC'), 'NOR3': ('Y=!(A+B+C);', 6, 'ABC'),
    'AND3': ('Y=A*B*C;', 8, 'ABC'), 'OR3': ('Y=A+B+C;', 8, 'ABC'),
    'AOI21': ('Y=!(A*B+C);', 6, 'ABC'), 'OAI21': ('Y=!((A+B)*C);', 6, 'ABC'),
    'AOI22': ('Y=!(A*B+C*D);', 8, 'ABCD'), 'OAI22': ('Y=!((A+B)*(C+D));', 8, 'ABCD'),
    'MUX2': ('Y=B*C+A*!C;', 12, 'ABC'),
}
course = ['NOT', 'NAND', 'NOR', 'AND', 'OR', 'XOR', 'XNOR']
SETS = {
    'nand': ['NOT', 'NAND'],
    'course': course,
    'course_mux': course + ['MUX2'],
    'course_mux_3in': course + ['MUX2', 'NAND3', 'NOR3', 'AND3', 'OR3'],
    'course_mux_aoi': course + ['MUX2', 'AOI21', 'OAI21', 'AOI22'],
    'course_mux_aoi_oai22': course + ['MUX2', 'AOI21', 'OAI21', 'AOI22', 'OAI22'],
    'z80': ['NOT', 'NAND', 'NOR', 'AND', 'OR', 'XOR', 'NAND3', 'NOR3', 'AND3', 'OR3', 'AOI21', 'OAI21', 'AOI22', 'MUX2'],
    'all': list(G),
}
yosys = os.environ.get('YOSYS') or sys.exit('set YOSYS to a yosys binary')
here = os.path.dirname(os.path.abspath(__file__))  # YoWASP sees only its working directory and below
ctl = sys.argv[1:] == ['control']
os.makedirs(os.path.join(here, 'out'), exist_ok=True)
if ctl:
    read = 'read_verilog rtl/lf_control.v'
else:
    read = 'read_verilog -sv rtl/lf_core.v\nread_verilog rtl/tl_parts.v'
top, tag = ('lf_control', 'control_') if ctl else ('lf_core', '')
os.makedirs(os.path.join(here, 'libs'), exist_ok=True)
os.makedirs(os.path.join(here, 'out'), exist_ok=True)
for s, names in SETS.items():
    for metric in ('gates', 'tr'):
        b = f'{s}_{metric}'
        o = tag + b
        with open(os.path.join(here, 'libs', b + '.genlib'), 'w') as f:
            for n in names:
                fn, t, pins = G[n]
                f.write(f'GATE {n} {1 if metric == "gates" else t} {fn}\n')
                f.writelines(f'  PIN {p} UNKNOWN 1 999 1 0 1 0\n' for p in pins)
            f.write('GATE BUF 99 Y=A;\n  PIN A NONINV 1 999 1 0 1 0\nGATE ZERO 0 Y=CONST0;\nGATE ONE 0 Y=CONST1;\n')
        with open(os.path.join(here, 'out', o + '.ys'), 'w') as f:
            f.write(f'{read}\n'
                    f'hierarchy -top {top}\nsynth -flatten -top {top}\ndffunmap\n'
                    f'abc -genlib libs/{b}.genlib\nopt_clean -purge\nstat\n')
        subprocess.run(['nice', '-n', '19', yosys, '-q', '-l', f'out/{o}.log', '-s', f'out/{o}.ys'],
                       cwd=here, check=True, stdout=subprocess.DEVNULL)
        st = open(os.path.join(here, 'out', o + '.log')).read().split('Printing statistics')[-1]
        c = {m[2]: int(m[1]) for m in re.finditer(r'^\s+(\d+)\s+(\S+)$', st, re.M) if m[2] in G}
        print(f'{b:26} gates {sum(c.values()):5}  wires {sum(len(G[k][2]) * v for k, v in c.items()):5}  transistors {sum(G[k][1] * v for k, v in c.items()):6}  '
              + ' '.join(f'{k}:{v}' for k, v in sorted(c.items())))
