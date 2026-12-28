"""only.py out limit name...: runs the world part for the sections with this text in their name, four at once, and prints time and failures."""
import os, shutil, signal, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); R = os.getcwd()
sys.path.insert(0, R + "/blood/e2e")
from core_tests import engine_folder
base, limit, names = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
def one(name):
	out = os.path.join(base, name.strip().replace(" ", "_")); shutil.rmtree(out, True); os.makedirs(out + "/foundations")
	with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as e, open(out + "/log", "w") as log:
		t = time.time()
		p = subprocess.Popen(os.environ.get("WRAP", "").split() + [S + "/dbg/blood_vectors2", out + "/foundations", "world"], cwd=engine_folder(e, R + "/build/blood-check/cpp"),
			env=dict(os.environ, TMPDIR=e, ONLY=name, LD_LIBRARY_PATH=R + "/build/blood-check/cpp/gemrb/core"), stdout=log, stderr=log, start_new_session=True)
		try: code = p.wait(limit)
		except subprocess.TimeoutExpired: code = "TIME LIMIT"
		try: os.killpg(p.pid, signal.SIGKILL)
		except ProcessLookupError: pass
		p.wait()
	return name, code, time.time() - t, out
with ThreadPoolExecutor(4) as pool:
	for name, code, t, out in pool.map(one, names):
		print(f"== {name!r}: exit {code}, {t:.0f} s")
		lines = [l for l in open(out + "/log", errors="replace") if "libpng" not in l]
		print("".join(lines)[:900], end="")
