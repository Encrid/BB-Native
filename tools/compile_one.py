# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import importlib.util
import subprocess
import sys
import tempfile
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / '.toolchain' / 'tools'


def toolchain_fetch():
    sys.path.insert(0, str(TOOLS))
    spec = importlib.util.spec_from_file_location('fetch', TOOLS / 'fetch.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module, sys.modules['shared']


USAGE = 'usage: python tools/compile_one.py [--rows] <source> [<include folder> or -D<name>...]'


def compiled(zig, folder_out, source, args):
    command = [zig, 'cc', '-std=c23', '-c', source, '-o', str(Path(folder_out) / 'one.o')]
    for arg in args:
        command += [arg] if arg.startswith('-D') else ['-I', arg]
    return subprocess.run(command, capture_output=True, text=True, errors='replace')


def row_answer(zig, folder_out, args, words):
    wrong = [word for word in words if not word.startswith('-D')]
    if wrong:
        return 'compile_one: %s is not a define, and a row holds only -D<name> words\n' % wrong[0]
    done = compiled(zig, folder_out, args[0], args[1:] + words)
    said = [text for text in (done.stdout + done.stderr).splitlines() if text.strip()]
    return ''.join(text + '\n' for text in said) + 'status %d\n' % done.returncode


def main(args):
    rows = args[:1] == ['--rows']
    args = args[1:] if rows else args
    if not args:
        sys.exit(USAGE)
    if '--rows' in args:
        sys.exit('compile_one: --rows comes first, before the source')
    zig_config = tomllib.loads((ROOT / '.toolchain' / 'toolchain.toml').read_text(encoding='utf-8'))['zig']
    fetch, shared = toolchain_fetch()
    zig = fetch.zig_found(zig_config)
    if not zig:
        sys.exit('compile_one: zig %s is neither fetched nor on the path' % zig_config['version'])
    with tempfile.TemporaryDirectory(dir=shared.inside(ROOT)) as folder_out:
        if not rows:
            done = compiled(zig, folder_out, args[0], args[1:])
            sys.stdout.write(done.stdout + done.stderr)
            sys.exit(done.returncode)
        for line in sys.stdin:
            sys.stdout.write(row_answer(zig, folder_out, args, line.split()) + '\n')
            sys.stdout.flush()


main(sys.argv[1:])
