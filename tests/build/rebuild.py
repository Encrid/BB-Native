# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import subprocess
import sys
from pathlib import Path

SOURCE = '''#include "said.h"

[[gnu::visibility("default")]]
const char *said(void)
{
    return (SAID);
}
'''
ARTIFACTS = '''[[artifact]]
name = "said"
kind = "library"
folder = "built"
sources = ["said.c"]
include = ["."]
flags = ["{hidden}", "{system_defines}"]
'''
OWN = ['targets.toml', 'variables.toml', 'sources.toml']


def laid(root, build, case, target):
    config = case / '.toolchain' / 'config'
    config.mkdir(parents=True, exist_ok=True)
    for name in OWN:
        text = (root / '.toolchain' / 'config' / name).read_text(encoding='utf-8')
        (config / name).write_text(text.replace('{build}/third_party', build + '/third_party'), encoding='utf-8')
    (case / '.toolchain' / 'project.toml').write_text('[project]\nname = "said"\ntargets = ["%s"]\n' % target)
    (config / 'artifacts.toml').write_text(ARTIFACTS)
    (case / 'said.c').write_text(SOURCE)


def built(root, case, target, said):
    (case / 'said.h').write_text('#define SAID "%s"\n' % said)
    done = subprocess.run([sys.executable, str(root / '.toolchain' / 'tools' / 'build.py'), '--root', str(case),
                           '--target', target], capture_output=True, text=True)
    if done.returncode:
        sys.exit('the build after %s failed:\n%s%s' % (said, done.stdout, done.stderr))
    made = [path for path in (case / 'build' / target / 'scratch' / 'built').glob('*said.*')
            if path.suffix in ('.dll', '.so', '.dylib')][0].read_bytes()
    print('built after %s: %s' % (said, 'one' if b'said one' in made else 'two' if b'said two' in made else 'none'))


def main():
    root, build, case, target = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3]), sys.argv[4]
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        folder = case / str(number)
        laid(root, build, folder, target)
        built(root, folder, target, 'said one')
        built(root, folder, target, line.strip())
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
