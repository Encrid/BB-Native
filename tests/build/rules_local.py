# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The rule of the local file of the toolchain over generated homes, cache variables and texts.

Usage: rules_local.py <root> <case folder> [rule | <cut>]. A cut replaces 1 text of shared.py, and the rule must fail.
The rule: local() refuses a text iff it is no TOML, holds another key, is no text, is empty, is relative, names a file,
or names the home folder or a folder in a cache folder of the user (LOCALAPPDATA or home/AppData/Local,
XDG_CACHE_HOME or home/.cache, home/Library/Caches), with the case folded as the system folds it.
Each refusal gives its text of the table, and no refusal makes a folder.
"""
import os
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rule_tools import Mix, chosen, loaded, summary  # noqa: E402

SEEDS = 64
NAME = '.toolchain/config/toolchain.local.toml'
FOLDS = os.name == 'nt' or sys.platform == 'darwin'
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


def flipped(mix, text):
    return text.swapcase() if mix.below(4) == 0 else text


def generated(mix, folder):
    """One input: the environment, the text of the local file, and the refusal that the rule wants (or None)."""
    home = folder / 'user'
    local_set = mix.pick([None, home / 'local', folder / 'elsewhere' / 'local'])
    xdg_set = mix.pick([None, home / 'xdg', folder / 'elsewhere' / 'xdg'])
    env = {'HOME': str(home), 'USERPROFILE': str(home)}
    if local_set:
        env['LOCALAPPDATA'] = str(local_set)
    if xdg_set:
        env['XDG_CACHE_HOME'] = str(xdg_set)
    kind = mix.below(12)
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
        target = folder / 'a-file'
        return env, "[build]\nzig_global_cache = '%s'\n" % target.as_posix(), ('file', target, 'make')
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
    base, refused = roots[mix.pick(sorted(roots))]
    tail = mix.pick(['', 'zig', 'zig/inner'])
    if base == home and tail:
        refused = False
    text = (base / tail if tail else base).as_posix()
    shown = flipped(mix, text[len(folder.as_posix()):])
    if shown != text[len(folder.as_posix()):] and not FOLDS:
        refused = False
    target = Path(folder.as_posix() + shown)
    return env, "[build]\nzig_global_cache = '%s'\n" % target.as_posix(), ('kept', target) if refused else None


def one_seed(shared, seed, case):
    mix = Mix(seed)
    folder = case / str(seed)
    shutil.rmtree(folder, ignore_errors=True)
    (folder / 'user').mkdir(parents=True)
    env, text, wanted = generated(mix, folder)
    if wanted and len(wanted) == 3:
        wanted[1].write_text('a file\n')
        wanted = wanted[:2]
    (folder / '.toolchain' / 'config').mkdir(parents=True)
    (folder / '.toolchain' / 'config' / 'toolchain.local.toml').write_text(text, encoding='utf-8')
    before = sorted(path.as_posix() for path in folder.rglob('*'))
    saved = {key: os.environ.get(key) for key in ('HOME', 'USERPROFILE', 'LOCALAPPDATA', 'XDG_CACHE_HOME')}
    for key in saved:
        os.environ.pop(key, None)
    os.environ.update(env)
    try:
        said = shared.local(folder)
    except SystemExit as stop:
        said = str(stop.code)
    finally:
        for key, value in saved.items():
            os.environ.pop(key, None)
            if value is not None:
                os.environ[key] = value
    after = sorted(path.as_posix() for path in folder.rglob('*'))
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
    if before != after:
        return 'input %r with %r: the files changed' % (text, env)
    if not good:
        return 'input %r with %r: local() gave %r, the rule wants %r' % (text, env, said, want_text)
    return None


def main(argv):
    root, case = Path(argv[1]), Path(argv[2])
    cut = chosen(argv[3:], CUTS)
    shared = loaded(root / '.toolchain' / 'tools' / 'shared.py', 'shared_rule', cut)
    failed = []
    for seed in range(1, SEEDS + 1):
        fault = one_seed(shared, seed, case)
        if fault:
            failed.append(seed)
            print('seed %d, %s' % (seed, fault))
    return summary('local file', failed, SEEDS)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
