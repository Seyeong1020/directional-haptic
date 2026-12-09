import random
random.seed(1)
script = [("LEFT",3000,15),("UNKNOWN",4000,0),("LEFT",2000,15),("RIGHT",3000,15),
          ("CENTER",3000,15),("RIGHT",3000,25),("UNKNOWN",4000,0)]
t = 1000
lines = []
for d, dur, err in script:
    lines.append(f"T,{t},{d}")
    end = t + dur
    while t < end:
        if d == "UNKNOWN":
            raw, conf = d, 0.1
        else:
            raw, conf = d, round(random.uniform(.5, .9), 2)
            if random.random()*100 < err:
                raw = random.choice([x for x in ("LEFT","CENTER","RIGHT") if x != d])
        lines.append(f"D,{t},{raw},{conf},X,NONE")
        t += 100
open("sample.log", "w").write("\n".join(lines))