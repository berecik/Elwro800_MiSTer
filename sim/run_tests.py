#!/usr/bin/env python3
# run_tests.py [-u] [-q] [-j N] [name...]: regression test of the core in the simulator.
# Every test runs the core with the original ROM, types something and compares the last picture with sim/expected.txt.
# -q: only the short BASIC tests. A full run takes about 15 minutes, most of it for tapes and CP/J.
# -u writes the new results to expected.txt (look at the pictures first). Pictures and logs: sim/results/.
# ROMs and disks are not part of the core. Folders: ROMS (default ../roms), DISKS (../dyski), NETWORK (../../Elwro800_Software/siec).
import concurrent.futures, hashlib, os, re, shutil, subprocess, sys, time

S = os.path.dirname(os.path.abspath(__file__))
P = os.path.dirname(S)
ROMS = os.environ.get("ROMS", P + "/roms")
DISKS = os.environ.get("DISKS", P + "/dyski")
NETWORK = os.environ.get("NETWORK", os.path.dirname(P) + "/Elwro800_Software/siec")
OUT = S + "/results"
TEACHER = DISKS + "/CPJ-2.23-nauczyciel.dsk"
CPJ = "^@6||"
LOAD = "j~'~'|"
BEEP = "^@z1,0|"
NET = OUT + "/net/A," + OUT + "/net/B"
KEYPAD = "1e{70}{69}{72}{7a}{6b}{73}{74}{6c}{75}{7d}{71}{7b}{14a}{79}{7c}|"


def start(version):
    return f"{DISKS}/Siec - start CP-J {version}.dsk"


# name: (frames, keys, variables, text expected in the log)
TESTS = {
    "start": (200, "", {}, ""),
    "keys": (480, "1e='\\-[];,./~1~2~3~4~5~6|", {}, ""),
    "keys_shift": (540, "1e~7~8~9~0~-~=~[~]~;~'~,~.~/|", {}, ""),
    "keypad": (450, KEYPAD, {}, ""),
    "keys_original": (430, "1eabc123;:|", {"ORIGINAL": 1}, ""),
    "help_basic": (215, "?", {}, ""),
    "sound": (350, BEEP, {}, "dzwiek 261."),
    "joy_kempston": (330, "p^@i31|", {"JOY1": 17, "JOYFROM": 200}, ""),
    "joy_sinclair": (260, "", {"JOY1": 16, "JOYMODE1": 1, "JOYFROM": 200}, ""),
    "tape_tap": (1500, LOAD, {"TAPE": P + "/sim/results/tapes/test.tap"}, "tasma stoi"),
    "tape_tzx": (1500, LOAD, {"TAPE": P + "/sim/results/tapes/test.tzx"}, "tasma stoi"),
    "tape_fast": (700, LOAD, {"TAPE": P + "/sim/results/tapes/test.tap", "FAST": 1}, ""),
    "tape_network": (900, "", {"START": P + "/sim/results/tapes/test.tap", "NET": NET, "FAST": 1}, ""),
    "cpj_dir": (900, CPJ + "dir|", {"DISKA": TEACHER, "NUMBER": 2}, ""),
    "help_cpj": (700, CPJ + "?", {"DISKA": TEACHER, "NUMBER": 2}, ""),
    "net_223": (1350, CPJ + "______dir|", {"DISKA": start("2.23"), "NET": NET, "CCP23": NETWORK + "/system223.net", "NUMBER": 1}, ""),
    "net_224": (1350, CPJ + "______dir|", {"DISKA": start("2.24"), "NET": NET, "CCP": NETWORK + "/system224.net", "NUMBER": 1}, ""),
}


def run(cmd, **k):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", **k)


def simulate(name):
    frames, keys, var, _ = TESTS[name]
    t = time.time()
    e = {**os.environ, **{k: str(v) for k, v in var.items()}}
    if name != "start":
        e["STATE"] = OUT + "/started.state"  # skips the first 185 frames
    r = run([S + "/obj_dir/test_start", ROMS + "/boot.rom", f"{OUT}/{name}.ppm", str(frames), keys], env=e, timeout=2400)
    open(f"{OUT}/{name}.log", "w").write(r.stdout)
    ok = r.returncode == 0
    h = hashlib.sha256(open(f"{OUT}/{name}.ppm", "rb").read()).hexdigest()[:16] if ok else "crash"
    return name, h, r.stdout, time.time() - t


def tool(name, src, args):
    exe = f"{OUT}/{name}"
    r = run(["g++", "-std=c++20", "-O1", "-pthread", "-o", exe, f"{P}/junet/{src}"])
    if r.returncode == 0:
        r = run([exe] + args)
    open(f"{OUT}/{name}.log", "w").write(r.stdout)
    return name, r.returncode, r.stdout


def main():
    a = sys.argv[1:]
    update = "-u" in a
    if not os.path.exists(ROMS + "/boot.rom"):
        sys.exit("no boot.rom in " + ROMS)
    jobs = int(a[a.index("-j") + 1]) if "-j" in a else max(1, (os.cpu_count() or 2) // 2)
    names = [x for i, x in enumerate(a) if x in TESTS] or [n for n in TESTS if "-q" not in a or TESTS[n][0] < 600]
    everything = len(names) == len(TESTS)
    for n in list(names):  # tests without their disk or system file are skipped
        missing = [v for k, v in TESTS[n][2].items() if k in ("DISKA", "CCP", "CCP23") and not os.path.exists(v)]
        if missing:
            print("skip", n, "- no file", missing[0])
            names.remove(n)
    r = run(["make", "-s", "-C", S, "obj_dir/test_start", "obj_maps/test_maps"])
    if r.returncode:
        sys.exit(r.stdout[-3000:])
    shutil.rmtree(OUT, ignore_errors=True)
    for d in ("net/A", "net/B", "tapes", "write"):
        os.makedirs(f"{OUT}/{d}")
    for f in ("net/A/HELLO.TXT", "net/A/README.TXT", "net/B/NOTES.TXT"):
        open(f"{OUT}/{f}", "w").write("test\r\n" * 40)
    run([sys.executable, S + "/make_test_tape.py", OUT + "/tapes"])
    path = S + "/expected.txt"
    expected = dict(x.split() for x in open(path)) if os.path.exists(path) else {}
    bad = 0
    run([S + "/obj_dir/test_start", ROMS + "/boot.rom", OUT + "/none", "200"], env={**os.environ, "STATE": OUT + "/started.state"})
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        fs = [ex.submit(simulate, n) for n in names]
        tools = []
        if everything:
            tools = [
                ex.submit(tool, "net_disk", "test_disk.cpp", [OUT + "/net/A"]),
                ex.submit(tool, "net_write", "test_write.cpp", [OUT + "/write"]),
                ex.submit(tool, "net_tapes", "test_tapes.cpp", [OUT + "/new_tapes"]),
            ]
            if os.path.exists(ROMS + "/junior_mem_prom.bin"):
                r = run([S + "/obj_maps/test_maps", ROMS + "/junior_mem_prom.bin", ROMS + "/junior_io_prom.bin"])
                print("ok  " if r.returncode == 0 else "FAIL", "maps", r.stdout.strip())
                bad += r.returncode != 0
        for f in tools:
            n, w, o = f.result()
            print("FAIL" if w else "ok  ", n, (o.strip().splitlines() or [""])[-1])
            bad += w != 0
        for f in concurrent.futures.as_completed(fs):
            n, h, log, sec = f.result()
            text = TESTS[n][3]
            good = h != "crash" and text in log and (update or expected.get(n) == h)
            why = "" if good else " crash" if h == "crash" else f" no '{text}' in the log" if text not in log else f" picture {h}, expected {expected.get(n)}"
            print(f"{'ok  ' if good else 'FAIL'} {n} {sec:.0f} s{why}", flush=True)
            bad += not good
            if h != "crash":
                expected[n] = h
    if update:
        open(path, "w").write("".join(f"{n} {expected[n]}\n" for n in TESTS if n in expected))
    print("all passed" if not bad else f"{bad} failed")
    sys.exit(bad != 0)


main()
