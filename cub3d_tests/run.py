#!/usr/bin/env python3
"""Banc de tests externe cub3D (Python 3, Linux). Aucun changement du projet."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import time
from datetime import datetime

ROOT = Path(__file__).resolve().parent
CASES = json.loads((ROOT / "cases.json").read_text(encoding="utf-8"))
ERROR_PREFIX = re.compile(rb"(?m)^Error\r?\n[ \t]*\S")
SIGNAL_CODES = {128 + s.value for s in signal.Signals if s.value > 0}
COMMAND_LINE = {"a_no_argument", "a_empty_arg", "a_extra_arguments",
                "a_wrong_extension", "a_double_extension",
                "a_upper_extension", "a_no_dot_extension"}

def cli():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("binary", nargs="?", default="./cub3D", help="exécutable cub3D (depuis votre dossier courant)")
    p.add_argument("--list", action="store_true", help="liste tous les scénarios, sans exécuter")
    p.add_argument("--case", action="append", default=[], help="filtrer par identifiant ou préfixe (répétable)")
    p.add_argument("--include-exploratory", action="store_true", help="inclure les scénarios ambigus et de stress")
    p.add_argument("--smoke", action="store_true", help="tester aussi le démarrage des cartes valides et ESC via Xvfb/xdotool")
    p.add_argument("--open", metavar="ID", help="lancer une carte en mode interactif pour inspection visuelle")
    p.add_argument("--valgrind", action="store_true", help="Memcheck + suivi des descripteurs (beaucoup plus lent)")
    p.add_argument("--timeout", type=float, default=None, help="délai minimum par cas en secondes, défaut selon le manifeste")
    p.add_argument("--_headless", action="store_true", help=argparse.SUPPRESS)
    return p.parse_args()

def stop(proc):
    if proc.poll() is None:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
    proc.wait()

def excerpt(path):
    if not path.exists(): return b""
    with path.open("rb") as f:
        size = path.stat().st_size
        if size <= 524288: return f.read()
        start = f.read(262144)
        f.seek(-262144, 2)
        return start + b"\n[output truncated for classification]\n" + f.read()

def vg_args(log):
    return ["valgrind", "--leak-check=full", "--show-leak-kinds=all",
            "--errors-for-leak-kinds=definite,indirect,possible", "--error-exitcode=97",
            "--track-fds=yes", "--log-file=" + str(log)]

def run_xdotool(*args, timeout=4):
    return subprocess.run(["xdotool", *args], stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=timeout, check=False)

def visible_windows():
    result = run_xdotool("search", "--onlyvisible", "--name", ".+")
    if result.returncode not in (0, 1):
        raise RuntimeError("xdotool search: " + result.stderr.decode(errors="replace").strip())
    return {line for line in result.stdout.decode().splitlines() if line.isdigit()}

def smoke_exit(proc, timeout):
    # This mode is automatically re-executed inside a separate Xvfb display.
    baseline = smoke_exit.baseline
    deadline = time.monotonic() + timeout
    ids = set()
    while time.monotonic() < deadline and proc.poll() is None:
        ids = visible_windows() - baseline
        if ids:
            break
        time.sleep(0.1)
    if not ids:
        if proc.poll() is not None:
            return "FAIL", "sortie avant ouverture d'une fenêtre"
        return "FAIL", "aucune fenêtre détectée dans le délai"
    time.sleep(0.35)
    if proc.poll() is not None:
        return "FAIL", "fermeture spontanée après l'ouverture de la fenêtre"
    window = sorted(ids, key=int)[-1]
    try:
        if run_xdotool("windowfocus", "--sync", window).returncode != 0:
            return "INCONCLUSIVE", "impossible de donner le focus (test visuel manuel)"
        # A press/release at the same instant can be missed by a key-state loop.
        if run_xdotool("keydown", "Escape").returncode != 0:
            return "INCONCLUSIVE", "impossible d'envoyer ESC"
        try:
            proc.wait(timeout=min(12.0, timeout))
        except subprocess.TimeoutExpired:
            return "FAIL", "fenêtre ouverte, mais ESC ne termine pas le programme"
        finally:
            run_xdotool("keyup", "Escape")
    except subprocess.TimeoutExpired:
        return "INCONCLUSIVE", "xdotool a dépassé son délai"
    return "PASS", "fenêtre ouverte puis fermée via ESC"

def classify(case, returncode, timed_out, output, smoke_result, valgrind):
    if timed_out:
        return "FAIL", "timeout : boucle infinie, attente ou fenêtre ouverte sur entrée rejetée"
    if returncode is None:
        return "FAIL", "aucun code de sortie"
    if returncode < 0:
        try: name = signal.Signals(-returncode).name
        except ValueError: name = str(-returncode)
        return "FAIL", "arrêt par signal " + name
    if returncode in SIGNAL_CODES:
        return "FAIL", f"code de sortie suspect {returncode} (signal possible)"
    if valgrind and returncode == 97:
        return "FAIL", "Valgrind signale une erreur mémoire ou une fuite (voir .valgrind.log)"
    if case["expected"] == "accept":
        status, reason = smoke_result or ("INCONCLUSIVE", "pas de résultat de fenêtre")
        if status != "PASS": return status, reason
        if returncode != 0: return "FAIL", f"fermeture avec code {returncode}"
        if ERROR_PREFIX.search(output): return "FAIL", "Error détecté malgré une carte valide"
        return status, reason
    if ERROR_PREFIX.search(output):
        if returncode == 0:
            return "WARN", "message Error explicite mais sortie 0 ; statut exact non imposé"
        return "PASS", "rejet propre avec Error et message explicite"
    if case["id"] in COMMAND_LINE and returncode != 0 and output.strip():
        return "WARN", "rejet avec diagnostic, sans format Error ; vérifier avec la grille"
    return "FAIL", "rejet sans diagnostic Error suivi d'un message"

def run_one(case, binary, args, logs):
    name = case["id"]
    out = logs / (name + ".stdout.log")
    err = logs / (name + ".stderr.log")
    vg_log = logs / (name + ".valgrind.log")
    cmd = [str(binary), *case["argv"]]
    if args.valgrind:
        cmd = vg_args(vg_log) + cmd
    timeout = max(case["timeout"], args.timeout or 0)
    if args.valgrind:
        timeout = max(20, timeout*4)
    start = time.monotonic()
    result = None
    timed_out = False
    if case["expected"] == "accept":
        smoke_exit.baseline = visible_windows()
    with out.open("wb") as stdout, err.open("wb") as stderr:
        proc = subprocess.Popen(cmd, cwd=ROOT, stdout=stdout, stderr=stderr,
                                stdin=subprocess.DEVNULL, start_new_session=True)
        try:
            if case["expected"] == "accept":
                result = smoke_exit(proc, timeout)
                if proc.poll() is None:
                    # Preserve the actual smoke failure rather than classifying our SIGKILL.
                    stop(proc)
                    return result[0], result[1], time.monotonic()-start, None
            else:
                proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            timed_out = True
        except KeyboardInterrupt:
            stop(proc)
            raise
        finally:
            if proc.poll() is None:
                stop(proc)
    code = proc.returncode
    output = excerpt(out) + b"\n" + excerpt(err)
    status, detail = classify(case, code, timed_out, output, result, args.valgrind)
    return status, detail, time.monotonic()-start, code

def main():
    args = cli()
    selected = [c for c in CASES if not args.case or any(c["id"].startswith(f) for f in args.case)]
    if args.list:
        for c in selected:
            level = "exploratoire" if c["optional"] else "mandatory"
            print(f"{c['id']:28} {c['expected']:7} {level:13} {c['description']}")
        return 0
    binary = Path(args.binary).expanduser().resolve()
    if not binary.is_file() or not os.access(binary, os.X_OK):
        print(f"Exécutable absent ou non exécutable : {binary}", file=sys.stderr)
        return 2
    if args.timeout is not None and args.timeout <= 0:
        print("--timeout doit être strictement positif", file=sys.stderr)
        return 2
    if args.valgrind and not shutil.which("valgrind"):
        print("Valgrind absent. Installe-le ou retire --valgrind.", file=sys.stderr)
        return 2
    if args.open:
        c = next((c for c in CASES if c["id"] == args.open), None)
        if not c:
            print("ID inconnu. Utilise --list.", file=sys.stderr)
            return 2
        if c["expected"] != "accept":
            print("Pour les entrées invalides, utilise --case : le délai de sécurité reste actif.",file=sys.stderr)
            return 2
        cmd = [str(binary), *c["argv"]]
        if args.valgrind:
            logs = ROOT/"results"
            logs.mkdir(exist_ok=True)
            cmd = vg_args(logs/(c["id"]+"_"+datetime.now().strftime("%Y%m%d_%H%M%S")+".valgrind.log")) + cmd
        print(c["description"])
        return subprocess.call(cmd, cwd=ROOT)
    if args.smoke and not args._headless:
        if any(not shutil.which(tool) for tool in ("xvfb-run", "xdotool", "xauth")):
            print("Pour --smoke il faut xvfb-run, xauth et xdotool. Sinon lance les cartes avec --open.", file=sys.stderr)
            return 2
        cmd = ["xvfb-run", "-a", "-s", "-screen 0 2560x1440x24",
               sys.executable, str(Path(__file__).resolve()), str(binary)]
        # Use normalized flags, exactly once; the isolated display receives all synthetic keys.
        cmd += ["--smoke", "--_headless"]
        if args.include_exploratory: cmd += ["--include-exploratory"]
        if args.valgrind: cmd += ["--valgrind"]
        if args.timeout is not None: cmd += ["--timeout", str(args.timeout)]
        for prefix in args.case: cmd += ["--case", prefix]
        return subprocess.call(cmd, cwd=ROOT)
    if not os.environ.get("DISPLAY"):
        print("ATTENTION : DISPLAY absent. Un échec d'initialisation MLX peut fausser les tests."
              " Lance sous X11, ou xvfb-run -a python3 run.py ...", file=sys.stderr)
    selected = [c for c in selected if (args.include_exploratory or not c["optional"] or args.case)
                and (c["expected"] == "reject" or args.smoke)]
    if not selected:
        print("Aucun scénario sélectionné. Les cartes valides se testent via --open ou --smoke.")
        return 2
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    logs = ROOT / "results" / stamp
    logs.mkdir(parents=True,exist_ok=False)
    report = []
    print(f"{len(selected)} scénarios | {binary}\nJournaux : {logs}", flush=True)
    try:
        for c in selected:
            try:
                status, detail, elapsed, code = run_one(c, binary, args, logs)
            except (OSError, RuntimeError, subprocess.TimeoutExpired) as e:
                status, detail, elapsed, code = "INCONCLUSIVE", str(e), 0.0, None
            level = "exploratoire" if c["optional"] else "mandatory"
            report.append(dict(id=c["id"],niveau=level,etat=status,secondes=round(elapsed,3),code=code,detail=detail))
            print(f"{status:12} {c['id']:28} {elapsed:6.2f}s  {detail}"
                  + (" [exploratoire]" if c["optional"] else ""), flush=True)
    except KeyboardInterrupt:
        print("\nInterrompu : résultats déjà obtenus conservés.", file=sys.stderr)
    finally:
        with (logs/"rapport.csv").open("w",encoding="utf-8-sig",newline="") as f:
            w=csv.DictWriter(f,fieldnames=["id","niveau","etat","secondes","code","detail"],delimiter=";")
            w.writeheader();w.writerows(report)
        (logs/"rapport.json").write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n")
        with binary.open("rb") as f:
            sha=hashlib.file_digest(f,"sha256").hexdigest() if hasattr(hashlib,"file_digest") else hashlib.sha256(f.read()).hexdigest()
        (logs/"execution.json").write_text(json.dumps(dict(binary=str(binary),sha256=sha,argv=sys.argv,display=os.environ.get("DISPLAY"),planned=len(selected),completed=len(report)),ensure_ascii=False,indent=2)+"\n")
    strict=[r for r in report if r["niveau"]=="mandatory"]
    exploratory=[r for r in report if r["niveau"]=="exploratoire"]
    for name,group in [("Mandatory",strict),("Exploratoire",exploratory)]:
        if group:
            print(name+": "+", ".join(f"{k}={sum(r['etat']==k for r in group)}" for k in ["PASS","WARN","FAIL","INCONCLUSIVE"]))
    print(f"Rapport : {logs / 'rapport.csv'}")
    if len(report)!=len(selected) or any(r["etat"]=="INCONCLUSIVE" for r in strict): return 2
    return int(any(r["etat"]=="FAIL" for r in strict))

if __name__ == "__main__":
    sys.exit(main())
