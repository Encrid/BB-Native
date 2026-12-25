# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The rules of paths.py over generated files and exceptions.

Usage: rules_paths.py <root> <seeds> [rule | <cut>]. The file seeds holds 1 seed on each line. With no variant, each line of the input is a variant, as a table.
A cut replaces 1 text of paths.py, and the rules must fail.
The path rule: a fault is given for each generated path of a machine, at its line, with its text, and for no other text.
The exception rule: a path is excused iff an exception names its file and its whole text; each unused text is a fault.
The refusal rule: an exception is refused iff it is not a list of paths, 1 list of texts or of keys, and why.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rule_tools import Mix, chosen, loaded, reached, rows, seeds_of, summary, told  # noqa: E402

BS = chr(92)
CUTS = {
    'lowercase': ("[A-Za-z]:(?:/", "[A-Z]:(?:/"),
    'flag': ("(?<=-[IL])|", ""),
    'escaped': ("(?:\\\\{4}|\\\\{2}|\\\\)(?=' + NAME + '{2}))'", "(?:\\\\)(?=' + NAME + '{2}))'"),
    'roots': ("home|Users|root|var/folders|mnt/[a-z]", "home|Users|root|mnt/[a-z]"),
    'bash': ("(DRIVE, ROOTS, BASH, SHARE)", "(DRIVE, ROOTS, SHARE)"),
    'share': ("wsl\\$|wsl\\.localhost|", ""),
    'whole': ("allowed = [one for one in exception.get('texts', []) if text.startswith(one, at)]",
              "allowed = [one for one in exception.get('texts', []) if one in text]"),
    'folder': ("return len(parts) == len(wanted) and", "return"),
    'why': ("                or not exception.get('why'):", ":"),
}
REFUSED = 'each exception states a list of paths, a list of texts or of keys, and why'
KINDS = ['drive', 'drive in lower case', 'drive after a flag', 'escaped drive', 'root', 'var/folders', 'git-bash drive',
         'share', 'wsl share', 'excused path', 'unexcused path', 'unused text', 'kept exception', 'refused exception',
         'exception with no why']
SEEN = set()


def machine_token(mix, kind=None, root=None):
    """A generated path of a machine: (the text in the file, the text of its fault). A kind or a root forces it."""
    kind = mix.below(7) if kind is None else kind
    name = mix.pick(['Work', 'notes', 'x1', 'Sdk', 'a.b', 'one-two'])
    if kind == 0:
        drive = mix.pick('CDEZcdez')
        sep = mix.pick(['/', BS, BS * 2, BS * 4])
        flag = mix.pick(['', '-I', '-L'])
        SEEN.add('drive')
        if drive.islower():
            SEEN.add('drive in lower case')
        if flag:
            SEEN.add('drive after a flag')
        if sep in (BS * 2, BS * 4):
            SEEN.add('escaped drive')
        return flag + drive + ':' + sep + name, drive + ':' + sep
    if kind == 1:
        root = root or mix.pick(['home', 'Users', 'root', 'var/folders', 'mnt/' + mix.pick('cdz')])
        SEEN.add('var/folders' if root == 'var/folders' else 'root')
        return '/' + root + '/' + name, '/' + root + '/'
    if kind == 2:
        SEEN.add('git-bash drive')
        top = mix.pick(['Users', 'Windows', 'Work', 'Projects'])
        drive = mix.pick('cdz')
        return '/%s/%s/%s' % (drive, top, name), '/%s/%s/' % (drive, top)
    if kind == 3:
        lead = mix.pick([BS * 2, BS * 4])
        sep = BS if lead == BS * 2 else mix.pick([BS, BS * 2])
        server = mix.pick(['server', 'host-2', 'Nas'])
        SEEN.add('share')
        return lead + server + sep + name, lead + server + sep
    if kind == 4:
        share = mix.pick(['wsl$', 'wsl.localhost'])
        SEEN.add('wsl share')
        lead = mix.pick([BS * 2, BS * 4])
        return lead + share + BS + 'Ubuntu', lead + share
    return None


def plain_token(mix):
    return mix.pick(['Read', 'the', 'https://example.org/a#/home/x', 'http://[::1]/home/y', '~/notes',
                     '%d:' + BS + 'n', '(?i:' + BS + 'w+)', 'home/case', 'D/Work', 'c/Users/x', 'run', 'A:' + BS + 'n,'])


def generated_file(mix):
    lines, wanted = [], []
    for number in range(1, 2 + mix.below(5)):
        words = []
        for _ in range(1 + mix.below(6)):
            token = machine_token(mix) if mix.below(3) == 0 else None
            if token:
                words.append(token[0])
                wanted.append((number, 'a path of a machine: ' + token[1]))
            else:
                words.append(plain_token(mix))
        lines.append(' '.join(words) + '.')
    words = []
    for kind, root in ((0, None), (1, 'var/folders'), (1, None), (2, None), (3, None), (4, None)):
        token = machine_token(mix, kind, root)
        words.append(token[0])
        wanted.append((len(lines) + 1, 'a path of a machine: ' + token[1]))
    lines.append(' '.join(words) + '.')
    return '\n'.join(lines) + '\n', wanted


def path_rule(paths, seed):
    mix = Mix(seed)
    text, wanted = generated_file(mix)
    got = [(line, fault) for _, line, fault in paths.machine('docs/a.md', text.encode('utf-8'), [])]
    if sorted(got) != sorted(wanted):
        return 'input %r: faults %r, the rule wants %r' % (text, got, wanted)
    return None


FILES = ['docs/a.md', 'docs/b.md', 'docs/sub/a.md']
PATTERNS = {'docs/a.md': {'docs/a.md'}, 'docs/b.md': {'docs/b.md'}, 'docs/*.md': {'docs/a.md', 'docs/b.md'},
            'docs/*/a.md': {'docs/sub/a.md'}, '*.md': set()}


def exception_rule(paths, seed):
    mix = Mix(seed)
    texts = ['D' + chr(58) + '/Work/n%d' % one for one in range(4)]
    files = {}
    for path in FILES:
        held = [one for one in texts if mix.below(2)]
        files[path] = held
    listed = []
    for _ in range(1 + mix.below(3)):
        pattern = mix.pick(list(PATTERNS))
        named = [one for one in texts if mix.below(3) == 0] or [mix.pick(texts)]
        listed.append({'paths': [pattern], 'texts': named, 'why': 'A case.', 'used': set()})
    got = []
    for path, held in files.items():
        data = ''.join('Read %s now.\n' % one for one in held).encode('utf-8')
        got += [(path, fault) for path, _, fault in paths.machine(path, data, listed)]
    got += [('unused', at, one) for at, exception in enumerate(listed) for one in exception['texts']
            if (exception['paths'][0], one) not in exception['used']]
    wanted, used = [], set()
    for path, held in files.items():
        for one in held:
            excusing = [(at, one) for at, e in enumerate(listed) if path in PATTERNS[e['paths'][0]] and one in e['texts']]
            if excusing:
                used.add(excusing[0])
                SEEN.add('excused path')
            else:
                wanted.append((path, 'a path of a machine: D' + chr(58) + '/'))
                SEEN.add('unexcused path')
    wanted += [('unused', at, one) for at, e in enumerate(listed) for one in e['texts'] if (at, one) not in used]
    if any(one[0] == 'unused' for one in wanted):
        SEEN.add('unused text')
    if sorted(got) != sorted(wanted):
        return 'input files %r, exceptions %r: faults %r, the rule wants %r' % (
            files, [(e['paths'], e['texts']) for e in listed], sorted(got), sorted(wanted))
    return None


def refusal_rule(paths, seed, folder):
    """Each seed checks 1 generated shape, 1 shape that is whole but for its why, and 1 whole shape."""
    mix = Mix(seed)
    for forced in (None, 'no why', 'whole'):
        fault = one_shape(paths, mix, folder, forced)
        if fault:
            return fault
    return None


def one_shape(paths, mix, folder, forced):
    exception = {}
    shape = {}
    for key, values in (('paths', [['docs/a.md'], 'docs/a.md', [], None]),
                        ('texts', [['D' + chr(58) + '/Work/notes'], [], None, None]),
                        ('keys', [['engine.path'], [], None, None]),
                        ('why', ['A case.', '', None])):
        value = mix.pick(values)
        if forced:
            listed = mix.pick(['texts', 'keys'])
            value = {'paths': ['docs/a.md'], 'texts': ['D' + chr(58) + '/Work/notes'] if listed == 'texts' else None,
                     'keys': ['engine.path'] if listed == 'keys' else None,
                     'why': mix.pick(['', None]) if forced == 'no why' else 'A case.'}[key]
        shape[key] = value
        if value is not None:
            exception[key] = value
    lists = [key for key in ('texts', 'keys') if key in exception]
    valid = isinstance(exception.get('paths'), list) and bool(exception['paths']) and len(lists) == 1 \
        and isinstance(exception[lists[0]], list) and bool(exception[lists[0]]) and bool(exception.get('why'))
    paths.config = lambda root: {'paths': {'exception': [dict(exception)]}}
    try:
        paths.exceptions(folder)
        said = None
    except SystemExit as stop:
        said = str(stop.code)
    wanted = None if valid else '%s: [[paths.exception]]: %s' % (Path(sys.argv[0]).name, REFUSED)
    SEEN.add('kept exception' if valid else 'refused exception')
    if forced == 'no why':
        SEEN.add('exception with no why')
    if said != wanted:
        return 'input %r: the check said %r, the rule wants %r' % (shape, said, wanted)
    return None


def variant(root, seeds, name):
    """Runs the 3 rules on 1 variant: rule, or a cut. Gives 1 if a rule fails."""
    cut = chosen([name], CUTS)
    paths = loaded(root / '.toolchain' / 'tools' / 'paths.py', 'paths_rule_' + name, cut)
    SEEN.clear()
    status = 0
    for rule, check in (('path', lambda seed: path_rule(paths, seed)),
                        ('exception', lambda seed: exception_rule(paths, seed)),
                        ('refusal', lambda seed: refusal_rule(paths, seed, root))):
        failed = []
        for seed in seeds:
            fault = check(seed)
            if fault:
                failed.append(seed)
                print('seed %d: %s' % (seed, fault))
        status |= summary(rule, failed, len(seeds))
    if reached('paths', KINDS, SEEN):
        status = 1
    else:
        print('the paths rules reached each kind of input')
    told(name, status)
    return status


def main(argv):
    root, seeds = Path(argv[1]), seeds_of(argv[2])
    if len(argv) > 3:
        return variant(root, seeds, argv[3])
    return rows(lambda name: variant(root, seeds, name))


if __name__ == '__main__':
    sys.exit(main(sys.argv))
