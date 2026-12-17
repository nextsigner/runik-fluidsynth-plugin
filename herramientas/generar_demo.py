#!/usr/bin/env python3
"""Genera demo/himno_alegria.mid: el tema de la 9.ª sinfonía de Beethoven (dominio
público) para flauta, piano, contrabajo y batería suave. No necesita librerías.
Uso: python3 herramientas/generar_demo.py"""
import os
import struct

NEGRA = 480


def largo(n):
    b = [n & 0x7F]
    n >>= 7
    while n:
        b.append((n & 0x7F) | 0x80)
        n >>= 7
    return bytes(reversed(b))


def pista(eventos):
    """eventos: lista de (tiempo, orden, bytes)"""
    datos, t = b"", 0
    for cuando, _, e in sorted(eventos, key=lambda x: (x[0], x[1])):
        datos += largo(cuando - t) + e
        t = cuando
    datos += largo(0) + b"\xff\x2f\x00"
    return b"MTrk" + struct.pack(">I", len(datos)) + datos


def nota(ev, canal, t, dur, n, v):
    ev.append((int(t * NEGRA), 1, bytes([0x90 | canal, n, v])))
    ev.append((int((t + dur * 0.94) * NEGRA), 0, bytes([0x80 | canal, n, 0])))


# Melodía en DO mayor: (nota, duración en negras)
E, F, G, D, C, g = 76, 77, 79, 74, 72, 67
A1 = [(E, 1), (E, 1), (F, 1), (G, 1), (G, 1), (F, 1), (E, 1), (D, 1),
      (C, 1), (C, 1), (D, 1), (E, 1), (E, 1.5), (D, .5), (D, 2)]
A2 = A1[:12] + [(D, 1.5), (C, .5), (C, 2)]
B = [(D, 1), (D, 1), (E, 1), (C, 1), (D, 1), (E, .5), (F, .5), (E, 1), (C, 1),
     (D, 1), (E, .5), (F, .5), (E, 1), (D, 1), (C, 1), (D, 1), (g, 2)]
melodia = A1 + A2 + B + A2
DO, SOL = (48, 52, 55), (43, 50, 53)
acA1 = [DO, SOL, DO, SOL]
acA2 = [DO, SOL, DO, DO]
acB = [SOL, DO, SOL, SOL]
acordes = acA1 + acA2 + acB + acA2

tempo = [(0, 0, b"\xff\x51\x03" + struct.pack(">I", 60000000 // 116)[1:]),
         (0, 0, b"\xff\x58\x04\x04\x02\x18\x08")]
fl = [(0, 0, bytes([0xC0, 73]))]
pn = [(0, 0, bytes([0xC1, 0]))]
bj = [(0, 0, bytes([0xC2, 32]))]
bt = []
t = 4.0   # un compás de entrada
for n, d in melodia:
    nota(fl, 0, t, d, n, 100)
    t += d
for c, ac in enumerate([DO] + acordes):
    for p in range(4):
        base = c * 4 + p
        for n in (ac if p % 2 else ac[:1]):
            nota(pn, 1, base, 1, n + 12, 62)
        nota(bt, 9, base, .5, 42, 45)
        nota(bt, 9, base, .5, 36 if p % 2 == 0 else 37, 60)
    nota(bj, 2, c * 4, 2, ac[0] - 12, 85)
    nota(bj, 2, c * 4 + 2, 2, ac[0] - 5 if ac is DO else ac[0], 80)
assert t == 4 + len(acordes) * 4, t

pistas = [pista(x) for x in (tempo, fl, pn, bj, bt)]
destino = os.path.join(os.path.dirname(__file__), "..", "demo", "himno_alegria.mid")
with open(destino, "wb") as f:
    f.write(b"MThd" + struct.pack(">IHHH", 6, 1, len(pistas), NEGRA) + b"".join(pistas))
print("listo:", os.path.normpath(destino), len(melodia), "notas")
