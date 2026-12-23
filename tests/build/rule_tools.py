# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Shared parts of the rule programs of the tools: the generator, the cut load of a tool, the summary."""
import importlib.util
import sys
import types

MASK = (1 << 64) - 1


class Mix:
    """The splitmix64 generator. One seed gives one stream, on each machine."""

    def __init__(self, seed):
        self.state = seed & MASK

    def next(self):
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK
        z = self.state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
        return z ^ (z >> 31)

    def below(self, count):
        return self.next() % count

    def pick(self, items):
        return items[self.below(len(items))]


def loaded(path, name, cut=None):
    """Loads the tool at path as a module. A cut (text, replacement) replaces a text found 1 time, as tests/cut.py does."""
    source = path.read_text(encoding='utf-8')
    if cut:
        if source.count(cut[0]) != 1:
            sys.exit('%s: the text %r is found %d times, and a cut replaces it only when it is found 1 time'
                     % (path.as_posix(), cut[0], source.count(cut[0])))
        source = source.replace(cut[0], cut[1])
    sys.path.insert(0, str(path.parent))
    module = types.ModuleType(name)
    module.__file__ = str(path)
    exec(compile(source, str(path), 'exec'), module.__dict__)
    sys.modules[name] = module
    return module


def summary(rule, failed, count):
    print('the %s rule: %d seeds hold of %d' % (rule, count - len(failed), count))
    return 1 if failed else 0


def chosen(argv, cuts):
    """The cut that argv names after the root, or None. An unknown name stops the program."""
    name = argv[0] if argv else 'rule'
    if name != 'rule' and name not in cuts:
        sys.exit('unknown variant %s: the variants are rule, %s' % (name, ', '.join(cuts)))
    return None if name == 'rule' else cuts[name]
