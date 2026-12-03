import random, subprocess, sys
exe, out = sys.argv[1], sys.argv[2]
keys = ["A","B","U","D","L","R","S","E","RT","LT","A","A","U","D","L","R"]
bad = 0
for seed in range(int(sys.argv[3])):
    rnd = random.Random(seed)
    toks = ["w20"]
    for _ in range(1500):
        r = rnd.random()
        if r < 0.02: toks.append(f"set:event={rnd.randint(1,12)}")
        elif r < 0.03: toks.append(f"set:day={rnd.choice([6,7,13,14,20,21,40])}")
        elif r < 0.035: toks.append("set:boss")
        elif r < 0.04: toks.append("set:mice")
        elif r < 0.045: toks.append("set:mixed")
        elif r < 0.05: toks.append("set:endnight")
        elif r < 0.055: toks.append(f"set:hearts={rnd.randint(0,4)}")
        else: toks.append(rnd.choice(keys))
        toks.append(f"w{rnd.choice([1,2,3,5,10,30,90])}")
    p = subprocess.run([exe, out] + toks, capture_output=True, text=True, timeout=600)
    err = [l for l in (p.stderr + p.stdout).splitlines() if "runtime error" in l or "ERROR" in l or "SUMMARY" in l]
    if p.returncode != 0 or err:
        bad += 1
        print("seed", seed, "rc", p.returncode, err[:3])
print("runs with problems:", bad)
