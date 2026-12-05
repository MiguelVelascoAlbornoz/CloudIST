#!/usr/bin/env python3
"""
Lanza varios clientes CloudIST en paralelo, cada uno con su id y sus fifos
(/tmp/CloudIST/req<id> y /tmp/CloudIST/resp<id>).

Ejemplos:
  python3 run_clients.py configs/                 # un cliente por cada .conf
  python3 run_clients.py a.conf b.conf -n 6       # 6 clientes, reparte los .conf en round-robin
  python3 run_clients.py configs/ --stdout
"""
import argparse
import subprocess
import sys
import threading
import time
from pathlib import Path


def collect_confs(paths):
    confs = []
    for p in map(Path, paths):
        if p.is_dir():
            confs += sorted(p.glob("*.conf"))
        else:
            confs.append(p)
    return confs


def pump(proc, cid, log, to_stdout):
    for line in proc.stdout:
        log.write(line)
        log.flush()
        if to_stdout:
            print(f"[c{cid}] {line}", end="", flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("confs", nargs="+", help="ficheros .conf o carpetas con .conf")
    ap.add_argument("-n", "--num", type=int, default=0,
                    help="nº de clientes (por defecto, uno por .conf)")
    ap.add_argument("--client-exe", default="build/client/out/release/CloudIST.exe")
    ap.add_argument("--register", default="/tmp/CloudIST/server", help="fifo de registro del servidor")
    ap.add_argument("--pipe-dir", default="/tmp/CloudIST")
    ap.add_argument("--first-id", type=int, default=1)
    ap.add_argument("--out-dir", default="client_logs")
    ap.add_argument("--stagger", type=float, default=0.1, help="segundos entre lanzamientos")
    ap.add_argument("--stdout", action="store_true", help="mostrar también la salida en pantalla")
    a = ap.parse_args()

    confs = collect_confs(a.confs)
    if not confs:
        sys.exit("No se encontraron .conf")
    n = a.num or len(confs)

    out = Path(a.out_dir)
    out.mkdir(parents=True, exist_ok=True)

    procs = []
    for i in range(n):
        cid = a.first_id + i
        conf = confs[i % len(confs)]
        req = f"{a.pipe_dir}/req{cid}"
        resp = f"{a.pipe_dir}/resp{cid}"
        cmd = [a.client_exe, str(cid), req, resp, a.register, str(conf)]
        log = open(out / f"client{cid}.log", "w")
        p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True)
        t = threading.Thread(target=pump, args=(p, cid, log, a.stdout), daemon=True)
        t.start()
        procs.append((cid, conf, p, t, log))
        print(f"[+] cliente {cid} -> {conf.name}")
        time.sleep(a.stagger)

    failed = 0
    for cid, conf, p, t, log in procs:
        rc = p.wait()
        t.join()
        log.close()
        print(f"[=] cliente {cid} ({conf.name}) terminó con rc={rc}")
        failed += rc != 0
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()