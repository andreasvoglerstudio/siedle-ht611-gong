import math, sys
SR = 7812.5
CTRL = 64 / SR  # Sekunden pro Steuertakt

def inc(f): return int(round(f * 65536 / SR))
def dec(tau): return int(round(65536 * CTRL / tau))

# ---- Tabellen ----
SIN = [int(round(127 * math.sin(2 * math.pi * i / 256))) for i in range(256)]
QS = [(n * n) // 4 for n in range(512)]

FORM = {'a': (730, 1090, 1.0), 'o': (450, 800, 1.0), 'm': (250, 1000, 0.6)}
def resp(f, F, bw): return 1 / (1 + ((f - F) / bw) ** 2)
def vowel_table(f0, v):
    F1, F2, G = FORM[v]
    K = int(3900 // f0)
    out = []
    for n in range(128):
        s = 0.0
        for k in range(1, K + 1):
            fk = k * f0
            a = G * k ** -1.3 * (resp(fk, F1, 90) + 0.6 * resp(fk, F2, 130) + 0.25 * resp(fk, 2500, 200))
            s += a * math.sin(2 * math.pi * k * n / 128)
        out.append(s)
    return out
OMF0 = [130, 216]
OMTAB = []
for f0 in OMF0:
    raw = [vowel_table(f0, v) for v in 'aom']
    peak = max(max(abs(x) for x in t) for t in raw)
    OMTAB.append([[int(round(127 * x / peak)) for x in t] for t in raw])

# ---- Klingende Teiltöne [(Frequenz, relative Amplitude, Abklingzeit s)] ----
def scaled(lst, total):
    s = sum(a for _, a, _ in lst)
    return [(inc(f), int(round(a * total / s)), dec(t)) for f, a, t in lst]

def bowl(f, T, parts):
    # BOWL = [[1,1,0.6],[2.71,.5,0],[5.15,.25,0]], tau_k = T/(1+0.5k)
    lst = [(f, 1, T), (f + 0.6, 1, T), (f * 2.71, 0.5, T / 1.5)]
    if parts == 4: lst.append((f * 5.15, 0.25, T / 2.0))
    return lst
def bonsho(f, T, lite=False):
    full = [(f, 1, T / 1.5), (f + 0.7, 1, T / 1.5), (f * 1.19, .6, T / 2.0), (f * 1.5, .5, T / 2.5),
            (f * 2, .7, T / 3.0), (f * 2 + 0.8, .7, T / 3.0), (f * 2.5, .3, T / 3.5)]
    if lite: return [full[0], full[1], full[2], full[4], full[5]]   # 5 statt 7 Oszillatoren
    return full

MELS = [
  dict(name='73 OM mit Klangschale', osc=scaled(bowl(880, 4.0, 3), 80), om=0, omStart=1000, omDur=3800, gain=170, len=5300),
  dict(name='74 Tempelglocke (Bonsho)', osc=scaled(bonsho(392, 3.2), 230), osc_lite=scaled(bonsho(392, 3.2, True), 230), om=255, omStart=0, omDur=0, gain=0, len=5100),
  dict(name='76 Zen-Schale (Rin)', osc=scaled(bowl(880, 4.0, 3), 230), om=255, omStart=0, omDur=0, gain=0, len=5100),
  dict(name='87 OM 432 Hz mit Klangschale', osc=scaled(bowl(432, 4.0, 4), 80), osc_lite=scaled(bowl(432, 4.0, 3), 80), om=1, omStart=1000, omDur=3800, gain=170, len=5300),
]
OMINC = [inc(130), inc(216)]

def arr(name, typ, vals, per=16):
    rows = []
    for i in range(0, len(vals), per):
        rows.append('  ' + ', '.join(str(v) for v in vals[i:i+per]))
    return 'const %s %s[] PROGMEM = {\n%s\n};\n' % (typ, name, ',\n'.join(rows))

blocks = []
blocks.append(arr('SINTAB', 'int8_t', SIN))
blocks.append(arr('QSTAB', 'uint16_t', QS, 12))
om = 'const int8_t OMTAB[2][3][128] PROGMEM = {\n'
for t in OMTAB:
    om += '  {\n'
    for vtab in t:
        om += '    {' + ', '.join(str(x) for x in vtab) + '},\n'
    om += '  },\n'
om += '};\n'
blocks.append(om)
osc_defs = ''
def emit(name, lst, comment):
    s = '// %s\nconst OscDef %s[] PROGMEM = {\n' % (comment, name)
    for (ic, a0, dc) in lst:
        s += '  { %d, %d, %d },\n' % (ic, a0, dc)
    return s + '};\n'
meldef = 'const MelDef MELS[NUM_MELODIES] PROGMEM = {\n'
for i, m in enumerate(MELS):
    omi = OMINC[m['om']] if m['om'] != 255 else 0
    if 'osc_lite' in m:
        osc_defs += '#if SYNTH_FULL\n' + emit('OSC%d' % i, m['osc'], m['name'] + ' (voll)') + '#else\n' + emit('OSC%d' % i, m['osc_lite'], m['name'] + ' (reduziert)') + '#endif\n'
        n = '#if SYNTH_FULL\n  { %d, OSC%d, %d, %d, %d, %d, %d, %d },\n#else\n  { %d, OSC%d, %d, %d, %d, %d, %d, %d },\n#endif\n' % (
            len(m['osc']), i, m['len'], m['om'], m['omStart'], m['omDur'], m['gain'], omi,
            len(m['osc_lite']), i, m['len'], m['om'], m['omStart'], m['omDur'], m['gain'], omi)
    else:
        osc_defs += emit('OSC%d' % i, m['osc'], m['name'])
        n = '  { %d, OSC%d, %d, %d, %d, %d, %d, %d },  // %s\n' % (len(m['osc']), i, m['len'], m['om'], m['omStart'], m['omDur'], m['gain'], omi, m['name'])
    meldef += n
meldef += '};\n'
blocks.append(osc_defs)
blocks.append(meldef)
open('tables.inc', 'w').write('\n'.join(blocks))
print('Tabellen erzeugt', [len(m['osc']) for m in MELS])
for i, m in enumerate(MELS): print(m['name'], 'Summe a0 =', sum(a for _, a, _ in m['osc']))
