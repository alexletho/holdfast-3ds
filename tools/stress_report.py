# Reads the stress ROM's results from an emulator save file: python3 tools/stress_report.py holdfast_stress.sav
import sys, struct, os
p = sys.argv[1]
if not os.path.exists(p): print("no save file"); sys.exit(1)
d = open(p, 'rb').read(); F = 280896
if d[0x7F00:0x7F04] != b'STRS': print("no stress results in", p); sys.exit(1)
for i, name in enumerate(("1x", "2x", "4x")):
    fr, lag, mx, sw, sa, ma, bu, ss = struct.unpack_from("<8I", d, 0x7F04 + i * 32)
    if fr == 0: print(name, "no frames"); continue
    print(f"{name}: frames {fr} skipped {lag} ({100*lag/fr:.1f}%)  CPU avg {100*sw*256/fr/F:.0f}% "
          f"(rules {100*ss*256/fr/F:.0f}%, rest {100*(sw-ss)*256/fr/F:.0f}%)  max {100*mx/F:.0f}%  mice avg {sa/fr:.0f}")
