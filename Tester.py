#!/usr/bin/env python3
"""
Lanza el servidor CloudIST y varios clientes en paralelo, cada uno con su id y
sus fifos (/tmp/CloudIST/req<id> y /tmp/CloudIST/resp<id>).
Cada linea de log lleva timestamp. Logs en --out-dir: server.log y client<id>.log

Ejemplos:
  python3 run_clients.py configs/                 # un cliente por cada .conf
  python3 run_clients.py a.conf b.conf -n 6       # 6 clientes, reparte los .conf en round-robin
  python3 run_clients.py configs/ --stdout
  python3 run_clients.py configs/ --linger 40     # servidor vivo 40 s tras acabar los clientes
"""
import argparse
import os
import shutil
import signal
import stat
import subprocess
import sys
import threading
import time
from datetime import datetime
from pathlib import Path

T0 = time.monotonic()


def stamp():
    now = datetime.now().strftime("%H:%M:%S.%f")[:-3]
    return f"[{now} +{time.monotonic() - T0:7.2f}s]"


def collect_confs(paths):
    confs = []
    for p in map(Path, paths):
        if p.is_dir():
            confs += sorted(p.glob("*.conf"))
        else:
            confs.append(p)
    return confs


def line_buffered(cmd):
    # Con stdout en un pipe, C bufferiza todo; stdbuf lo hace line-buffered
    # para que el timestamp sea el del printf y no el del volcado final.
    if shutil.which("stdbuf"):
        return ["stdbuf", "-oL", "-eL"] + cmd
    return cmd


def pump(proc, tag, log, to_stdout):
    for line in proc.stdout:
        stamped = f"{stamp()} {line}"
        log.write(stamped)
        log.flush()
        if to_stdout:
            print(f"[{tag}] {stamped}", end="", flush=True)


def wait_for_fifo(path, server, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if server.poll() is not None:
            return False
        try:
            if stat.S_ISFIFO(os.stat(path).st_mode):
                return True
        except FileNotFoundError:
            pass
        time.sleep(0.05)
    return False


def stop_server(server):
    if server.poll() is not None:
        return
    try:
        os.killpg(server.pid, signal.SIGTERM)  # tambien mata las VMs hijas
        server.wait(timeout=3)
    except subprocess.TimeoutExpired:
        os.killpg(server.pid, signal.SIGKILL)
        server.wait()
    except ProcessLookupError:
        pass


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("confs", nargs="+", help="ficheros .conf o carpetas con .conf")
    ap.add_argument("-n", "--num", type=int, default=0,
                    help="nº de clientes (por defecto, uno por .conf)")
    ap.add_argument("--client-exe", default="build/client/out/release/CloudIST.exe")
    ap.add_argument("--server-exe", default="build/out/release/CloudIST.exe")
    ap.add_argument("--no-server", default=False)
    ap.add_argument("--servers", type=int, default=1)
    ap.add_argument("--ram", type=int, default=17000)
    ap.add_argument("--disk", type=int, default=40000)
    ap.add_argument("--cpus", type=float, default=600)
    ap.add_argument("--cores", type=float, default=4, help="cores locales para CloudIST")
    ap.add_argument("--max-clients", type=int, default=0,
                    help="por defecto, el nº de clientes lanzados")
    ap.add_argument("--linger", type=float, default=30,
                    help="segundos con el servidor vivo tras acabar los clientes (-1 = hasta Ctrl+C)")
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

    # ---- servidor primero ----
    if not a.no_server:
        server_cmd = [a.server_exe, str(a.servers), str(a.ram), str(a.disk), f"{a.cpus:g}",
                  f"{a.cores:g}", str(a.max_clients or n), a.register]
        server_log = open(out / "server.log", "w")
        # start_new_session: sesion propia para poder matar servidor + VMs con killpg
        server = subprocess.Popen(line_buffered(server_cmd), stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              text=True, start_new_session=True)
        st = threading.Thread(target=pump, args=(server, "server", server_log, a.stdout), daemon=True)
        st.start()
        print(f"[+] servidor: {' '.join(server_cmd)}")

        if not wait_for_fifo(a.register, server, 10):
            print("[!] el servidor no creó el fifo de registro (¿murió al arrancar? mira server.log)")
            stop_server(server)
            st.join(timeout=1)
            server_log.close()
            sys.exit(1)
        print("[+] servidor listo")

    procs = []
    failed = 0
    try:
        for i in range(n):
            cid = a.first_id + i
            conf = confs[i % len(confs)]
            req = f"{a.pipe_dir}req{cid}"
            resp = f"{a.pipe_dir}resp{cid}"
            cmd = [a.client_exe, str(cid), req, resp, a.register, str(conf)]
            log = open(out / f"client{cid}.log", "w")
            p = subprocess.Popen(line_buffered(cmd), stdin=subprocess.DEVNULL,
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            t = threading.Thread(target=pump, args=(p, f"c{cid}", log, a.stdout), daemon=True)
            t.start()
            procs.append((cid, conf, p, t, log))
            print(f"{stamp()} [+] cliente {cid} -> {conf.name}")
            time.sleep(a.stagger)

        for cid, conf, p, t, log in procs:
            rc = p.wait()
            t.join()
            log.close()
            print(f"{stamp()} [=] cliente {cid} ({conf.name}) terminó con rc={rc}")
            failed += rc != 0

        # Las VMs siguen corriendo en el servidor: dejarlo vivo para ver sus timeouts
        if a.linger < 0:
            print("[*] servidor vivo hasta Ctrl+C")
            while server.poll() is None:
                time.sleep(0.5)
        elif a.linger > 0:
            print(f"{stamp()} [*] servidor vivo {a.linger:g}s más")
            deadline = time.monotonic() + a.linger
            while time.monotonic() < deadline and server.poll() is None:
                time.sleep(0.2)
    except KeyboardInterrupt:
        print("\n[!] Ctrl+C")
        for _, _, p, _, _ in procs:
            if p.poll() is None:
                p.terminate()
    finally:
        stop_server(server)
        st.join(timeout=1)
        server_log.close()
        print(f"{stamp()} [=] servidor parado")

    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()