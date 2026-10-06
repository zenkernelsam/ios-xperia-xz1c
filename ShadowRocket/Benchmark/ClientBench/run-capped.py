"""Launch a command under an explicit CPU affinity cap (children inherit)."""
import subprocess
import sys

import psutil

CORES = 14  # 14/20 logical cores = 70%


def main() -> int:
    psutil.Process().cpu_affinity(list(range(CORES)))
    aff = psutil.Process().cpu_affinity()
    print(f"[run-capped] affinity set to {len(aff)} cores: {aff}", flush=True)
    return subprocess.call(sys.argv[1:])


if __name__ == "__main__":
    raise SystemExit(main())
