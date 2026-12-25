# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The rule of the local file of the toolchain over generated homes, cache variables and texts.

Usage: rules_local.py <root> <seeds> <case folder> [rule | <cut>]. The file seeds holds 1 seed on each line. With no variant, each line of the input is a variant, as a
table. A cut replaces 1 text of shared.py, and the rule must fail.
The rule: local() refuses a text iff it is no TOML, holds another key, is no text, is empty, is relative, names a file,
or names the home folder or a folder in a cache folder of the user (LOCALAPPDATA or home/AppData/Local,
XDG_CACHE_HOME or home/.cache, home/Library/Caches), with the case folded as the system folds it.
Each refusal gives its text of the table, and no refusal makes a folder.
Each seed checks 1 generated input, 3 forced inputs (so each refusal and each cache folder has 16 seeds), and 1 input
that names a sibling of a cache folder in effect: a folder whose name starts with the name of the cache folder, which the rule takes. The odd seeds run shared.py as on a system that
folds the case, so the fold cut fails on each system.
The local file is a text in memory, and the paths of the inputs are only texts. Only the file input opens a real file:
1 file in the case folder of each variant. After each input, the case folder holds only that file.
"""
import os
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rule_tools import Mix, chosen, loaded, reached, rows, seeds_of, summary, told  # noqa: E402

NAME = '.toolchain/config/toolchain.local.toml'
FOLDS = os.name == 'nt' or sys.platform == 'darwin'
REACH = ['toml', 'extra', 'number', 'empty', 'relative', 'file', 'kept home', 'kept cache', 'kept appdata',
         'kept library', 'kept local set', 'kept xdg set', 'kept in a folder of a cache', 'kept in another case',
         'taken folder', 'taken sibling of the local cache', 'taken sibling of the xdg cache',
         'taken sibling of the library cache']
SEEN = set()
FORCED = [0, 1, 2, 3, 4, 5, 'home', 'cache', 'appdata', 'library', 'local set', 'xdg set']
CUTS = {
    'xdg': ("os.environ.get('XDG_CACHE_HOME') or ", ""),
    'appdata': ("os.environ.get('LOCALAPPDATA') or ", ""),
    'library': (", home / 'Library' / 'Caches']", "]"),
    'home': ("key == folded(home) or ", ""),
    'fold': ("return text.casefold() if", "return text if"),
    'prefix': ("key.startswith(cache.rstrip('/') + '/')", "key.startswith(cache)"),
    'relative': ("if not folder.is_absolute():", "if False:"),
}
TEXTS = {
    'toml': "%s is no TOML: ",
    'extra': '%s holds only [build] zig_global_cache',
    'number': '%s: zig_global_cache is a text, the path of a folder',
    'empty': '%s: zig_global_cache is empty: write the path of a folder, or remove the key',
    'relative': '%s: zig_global_cache is %s, a relative path: write the absolute path of a folder',
    'file': '%s: zig_global_cache names %s, which is a file and not a folder',
    'kept': '%s: zig_global_cache names %s, which is the home folder or in a cache folder of the user: '
            'write a folder outside them',
}


class Text:
    """The local file of a root, in memory: each part of a path under the root gives the same file."""

    def __init__(self, text):
        self.text = text

    def __truediv__(self, part):
        return self

    def is_file(self):
        return True

    def read_text(self, encoding=None):
        return self.text


class Folding:
    """The sys module as shared.py sees it on a system that folds the case."""
    platform = 'darwin'

    def __getattr__(self, name):
        return getattr(sys, name)


def flipped(mix, text):
    return text.swapcase() if mix.below(4) == 0 else text


def sibling(mix, folder, home, local_set, xdg_set, folds):
    """An input that names a sibling of a cache folder in effect. The rule takes it."""
    caches = {'local': local_set or home / 'AppData' / 'Local', 'xdg': xdg_set or home / '.cache',
              'library': home / 'Library' / 'Caches'}
    which = mix.pick(sorted(caches))
    base = Path(caches[which].as_posix() + mix.pick(['-old', '2', '.bak', 'x']))
    tail = mix.pick(['', 'zig', 'zig/inner'])
    text = (base / tail if tail else base).as_posix()
    shown = flipped(mix, text[len(folder.as_posix()):]) if folds else text[len(folder.as_posix()):]
    SEEN.add('taken sibling of the %s cache' % which)
    return "[build]\nzig_global_cache = '%s'\n" % (folder.as_posix() + shown), None


def generated(mix, folder, force, folds):
    """One input: the environment, the text of the local file, and the refusal that the rule wants (or None).

    A force names the input: 'near' names a sibling of a cache folder in effect, a number a refusal, and a text the
    folder of a cache. With folds, the system folds the case.
    """
    home = folder / 'user'
    local_set = mix.pick([None, home / 'local', folder / 'elsewhere' / 'local'])
    xdg_set = mix.pick([None, home / 'xdg', folder / 'elsewhere' / 'xdg'])
    if force in ('local set', 'appdata'):
        local_set = home / 'local' if force == 'local set' else None
    if force in ('xdg set', 'cache'):
        xdg_set = home / 'xdg' if force == 'xdg set' else None
    env = {'HOME': str(home), 'USERPROFILE': str(home)}
    if local_set:
        env['LOCALAPPDATA'] = str(local_set)
    if xdg_set:
        env['XDG_CACHE_HOME'] = str(xdg_set)
    if force == 'near':
        return (env,) + sibling(mix, folder, home, local_set, xdg_set, folds)
    kind = mix.below(12) if force is None else force if isinstance(force, int) else 6
    if kind < 6:
        SEEN.add(['toml', 'extra', 'number', 'empty', 'relative', 'file'][kind])
    if kind == 0:
        return env, '[build]\nzig_global_cache = "C' + chr(58) + '\\Bad"\n', ('toml', None)
    if kind == 1:
        return env, mix.pick(['[build]\nzig_global_cache = "/x"\nother = 1\n', '[other]\nx = 1\n']), ('extra', None)
    if kind == 2:
        return env, '[build]\nzig_global_cache = %d\n' % mix.below(100), ('number', None)
    if kind == 3:
        return env, '[build]\nzig_global_cache = "%s"\n' % mix.pick(['', ' ', '  ']), ('empty', None)
    if kind == 4:
        given = mix.pick(['../shared-cache', 'cache/zig', 'zig'])
        return env, "[build]\nzig_global_cache = '%s'\n" % given, ('relative', given)
    if kind == 5:
        target = folder.parent / 'a-file'
        return env, "[build]\nzig_global_cache = '%s'\n" % target.as_posix(), ('file', target)
    roots = {
        'home': (home, True),
        'cache': (home / '.cache', xdg_set is None),
        'appdata': (home / 'AppData' / 'Local', local_set is None),
        'library': (home / 'Library' / 'Caches', True),
        'other': (home / 'other', False),
        'sibling': (home / '.cache-old', False),
        'outside': (folder / 'elsewhere' / 'shared', False),
    }
    if local_set:
        roots['local set'] = (local_set, True)
    if xdg_set:
        roots['xdg set'] = (xdg_set, True)
    root = mix.pick(sorted(roots)) if force is None else force
    base, refused = roots[root]
    tail = mix.pick(['', 'zig', 'zig/inner'])
    if force == 'home':
        tail = ''
    if base == home and tail:
        refused = False
    text = (base / tail if tail else base).as_posix()
    shown = flipped(mix, text[len(folder.as_posix()):])
    if shown != text[len(folder.as_posix()):] and not folds:
        refused = False
    if refused:
        SEEN.add('kept ' + root)
        if tail and base != home:
            SEEN.add('kept in a folder of a cache')
        if shown != text[len(folder.as_posix()):]:
            SEEN.add('kept in another case')
    else:
        SEEN.add('taken folder')
    target = Path(folder.as_posix() + shown)
    return env, "[build]\nzig_global_cache = '%s'\n" % target.as_posix(), ('kept', target) if refused else None


def one_seed(shared, seed, case):
    """Checks the inputs of a seed: a generated one, 3 forced ones, then a sibling of a cache folder."""
    mix = Mix(seed)
    folds = FOLDS or seed % 2 == 1
    folder = case / str(seed)
    shared.sys = Folding() if folds else sys
    forced = [FORCED[(seed * 3 + k) % len(FORCED)] for k in range(3)]
    for force in [None] + forced + ['near']:
        fault = one_input(shared, mix, folder, force, folds)
        if fault:
            return fault
    return None


def one_input(shared, mix, folder, force, folds):
    env, text, wanted = generated(mix, folder, force, folds)
    saved = {key: os.environ.get(key) for key in ('HOME', 'USERPROFILE', 'LOCALAPPDATA', 'XDG_CACHE_HOME')}
    for key in saved:
        os.environ.pop(key, None)
    os.environ.update(env)
    try:
        said = shared.local(Text(text))
    except SystemExit as stop:
        said = str(stop.code)
    finally:
        for key, value in saved.items():
            os.environ.pop(key, None)
            if value is not None:
                os.environ[key] = value
    after = sorted(path.name for path in folder.parent.rglob('*'))
    prefix = Path(sys.argv[0]).name + ': '
    if wanted is None:
        good = isinstance(said, Path)
        want_text = 'the folder is taken'
    else:
        kind, given = wanted
        table = TEXTS[kind]
        if kind == 'toml':
            want_text = prefix + table % NAME
            good = isinstance(said, str) and said.startswith(want_text)
        else:
            if given is None:
                want_text = prefix + table % NAME
            else:
                shown = given if isinstance(given, str) else given.resolve().as_posix()
                want_text = prefix + table % (NAME, shown)
            good = said == want_text
    if after != ['a-file']:
        return 'input %r with %r: the files changed' % (text, env)
    if not good:
        return 'input %r with %r: local() gave %r, the rule wants %r' % (text, env, said, want_text)
    return None


def variant(root, seeds, case, name):
    """Runs the rule on 1 variant: rule, or a cut. Gives 1 if the rule fails. A cut stops at its first failed seed."""
    cut = chosen([name], CUTS)
    shared = loaded(root / '.toolchain' / 'tools' / 'shared.py', 'shared_rule_' + name, cut)
    SEEN.clear()
    failed = []
    shutil.rmtree(case / name, ignore_errors=True)
    (case / name).mkdir(parents=True)
    (case / name / 'a-file').write_text('a file\n')
    run = 0
    for seed in seeds:
        if failed and name != 'rule':
            break
        run += 1
        fault = one_seed(shared, seed, case / name)
        if fault:
            failed.append(seed)
            print('seed %d: %s' % (seed, fault))
    status = summary('local file', failed, run)
    if reached('local file', REACH, SEEN):
        status = 1
    else:
        print('the local file rule reached each kind of input')
    told(name, status)
    return status


def main(argv):
    root, seeds, case = Path(argv[1]), seeds_of(argv[2]), Path(argv[3])
    if len(argv) > 4:
        return variant(root, seeds, case, argv[4])
    return rows(lambda name: variant(root, seeds, case, name))


if __name__ == '__main__':
    sys.exit(main(sys.argv))
