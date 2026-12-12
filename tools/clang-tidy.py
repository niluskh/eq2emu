"""Run Clang-Tidy on CMake sources and write a Markdown baseline to stdout."""

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
COMPONENTS = ("LoginServer", "WorldServer", "common")
VENDORED = {"common/xmlParser", "common/string_util", "WorldServer/Zone/raycast_mesh"}
DIAGNOSTIC = re.compile(
    r"^(.+):(\d+):(\d+): (warning|error|fatal error): (.*?)(?: \[([^]]+)\])?$"
)


def component(path):
    try:
        relative = path.relative_to(ROOT / "source")
    except ValueError:
        return None
    if relative.parts[0] in COMPONENTS and relative.with_suffix("").as_posix() not in VENDORED:
        return relative.parts[0]
    return None


def inspect_sources(args, failures):
    database = json.loads((args.build / "compile_commands.json").read_text())
    files = {(Path(entry["directory"]) / entry["file"]).resolve() for entry in database}
    # ClangTool applies every matching command, including both common variants.
    sources = sorted(path for path in files if component(path))
    if not sources:
        sys.exit("No first-party commands. Configure this checkout with CMake first.")
    print(f"{len(sources)} source files attempted.\n")
    command = [args.tool, "-p", str(args.build.resolve()), "--use-color=false"]
    command.extend("--extra-arg=" + flag for flag in args.extra_arg)

    def inspect(source):
        return subprocess.run(
            command + [str(source)], cwd=ROOT, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True, errors="replace"
        )

    with ThreadPoolExecutor(args.j) as pool:
        for source, result in zip(sources, pool.map(inspect, sources)):
            name = source.relative_to(ROOT)
            print(name, file=sys.stderr, flush=True)
            if result.returncode:
                failures.append(name)
                print(result.stdout, file=sys.stderr)
            yield result.stdout.splitlines(), not result.returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, nargs="?")
    parser.add_argument("--tool", default="clang-tidy")
    parser.add_argument("--extra-arg", action="append", default=[])
    parser.add_argument("-j", type=int, default=2)
    parser.add_argument("--compiler-log", type=Path, help="Summarize a GCC build log instead")
    args = parser.parse_args()
    if bool(args.build) == bool(args.compiler_log):
        parser.error("Supply a build directory or --compiler-log FILE")
    failures = []
    if args.compiler_log:
        batches = [(args.compiler_log.read_text(errors="replace").splitlines(), False)]
    else:
        batches = inspect_sources(args, failures)
    seen = set()
    counts = Counter()
    for lines, echo in batches:
        for line in lines:
            match = DIAGNOSTIC.match(line)
            if not match:
                continue
            filename, row, column, severity, message, check = match.groups()
            check = check or "unclassified"
            path = (ROOT / filename).resolve()
            group = component(path)
            key = (path, row, column, severity, message, check)
            if group and key not in seen:
                seen.add(key)
                counts[check, severity, group] += 1
                if echo:
                    print(line, file=sys.stderr)

    print("| Check | Severity | LoginServer | WorldServer | common |")
    print("| --- | --- | ---: | ---: | ---: |")
    for check, severity in sorted({key[:2] for key in counts}):
        values = [str(counts[check, severity, group]) for group in COMPONENTS]
        print("|", " | ".join([check, severity] + values), "|")
    print(f"\n{len(seen)} distinct diagnostics.")
    if failures:
        print(f"\nPartial results. Clang-Tidy failed on {len(failures)} files.\n")
        for name in failures:
            print(f"- `{name}`")
        sys.exit(1)


if __name__ == "__main__":
    main()
