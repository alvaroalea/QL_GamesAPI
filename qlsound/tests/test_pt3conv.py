#!/usr/bin/env python3
"""Prueba del conversor: tests/data/demo.pt3 -> binario -> player en C (verificacion) a 0,75 y 2,5 MHz; umbrales de calidad."""
import io
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
import pt3conv  # noqa: E402

mod = open(os.path.join(HERE, "data", "demo.pt3"), "rb").read()
loss = pt3conv.Loss()
data, tl, insts, segs = pt3conv.convert(mod, 4, loss)
fails = 0


def check(c, msg):
    global fails
    if not c:
        print("  FALLA:", msg)
        fails += 1


check(data[:4] == b"PSG1" and data[4] == 1 and data[5] == 4, "cabecera")
check(len(insts) <= 64 and not loss.c, "sin perdidas en la demo: %s" % dict(loss.c))
check(len(data) < 2 * len(mod), "tamano razonable (%d -> %d)" % (len(mod), len(data)))
with tempfile.NamedTemporaryFile(suffix=".bin") as f:
    f.write(data)
    f.flush()
    for clock in (750000, 2500000):
        st = pt3conv.verify(f.name, tl, 4, clock, io.StringIO())
        c = sorted(st["cents"])
        check(st["aud_mis"] == 0 and st["noise_mis"] == 0 and st["env_mis"] == 0, "sonido/ruido/envolvente a %d" % clock)
        check(c and sum(1 for x in c if x <= 35) >= 0.97 * len(c), "tono dentro de 35 centesimas a %d" % clock)
        check(max(st["vol"]) <= 1, "volumen a %d" % clock)
print("todo correcto" if not fails else "%d FALLOS" % fails)
sys.exit(1 if fails else 0)
