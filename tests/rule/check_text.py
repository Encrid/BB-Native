# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The check-text rule: each check of BB-Native fails a module with the text that BRIDGE_CHECK_TEXTS gives its code.

python tests/rule/check_text.py <root> <seed> <twin-host> <native-host> <native-direct>           runs the rule.
python tests/rule/check_text.py <root> <seed> <twin-host> <native-host> <native-direct> --swap    swaps the names of 2 ids: the false variant.

The ids are the values of enum bridge_check in include/bridge_check.h, and the names are the texts of
BRIDGE_CHECK_TEXTS in the same file, which BB-Wasm holds too. The id 0 is the unknown check. The seed shuffles
the ids. A check that BB-Native never makes, as it has no memory of its own for a module, is skipped and named.
For each id, the rule makes the input that triggers the check: a twin-host input with --raw, which turns off
the fault mask, or a native-host or native-direct input for a check that no twin module triggers. It runs the hosts at the same time,
each once with its inputs in the shuffled order, and claims that the first failed check of the run of an id has the text
of the id. A later check can follow from the first. An id with no input fails the rule.
A check of an unset entry, and the unknown check, need no input here: the nest rule, tests/nest/nest.c, claims their texts. An id whose input
runs on one system only is skipped on the other systems, and the rule names it.
"""
import random
import re
import subprocess
import sys
from pathlib import Path

# The input of each check: the host, and the input that triggers the check.
TRIGGERS = {
    'BRIDGE_CHECK_SLOT': ('twin', 'check-1'),
    'BRIDGE_CHECK_WRITE': ('twin', 'column-25'),
    'BRIDGE_CHECK_FIELD': ('host', 'column-11'),
    'BRIDGE_CHECK_TABLE': ('twin', 'check-5'),
    'BRIDGE_CHECK_COLUMN': ('twin', 'column-5'),
    'BRIDGE_CHECK_ROW': ('twin', 'column-1'),
    'BRIDGE_CHECK_ID': ('twin', 'check-9'),
    'BRIDGE_CHECK_KEPT': ('twin', 'check-11'),
    'BRIDGE_CHECK_TOGGLE': ('twin', 'check-27'),
    'BRIDGE_CHECK_OWNED': ('twin', 'check-31'),
    'BRIDGE_CHECK_ARENA': ('twin', 'check-29'),
    'BRIDGE_CHECK_SCRATCH': ('twin', 'check-35'),
    'BRIDGE_CHECK_SIZE': ('twin', 'check-25'),
    'BRIDGE_CHECK_QUERY': ('twin', 'check-19'),
    'BRIDGE_CHECK_SPAN': ('twin', 'check-17'),
    'BRIDGE_CHECK_OBSERVER': ('twin', 'check-21'),
    'BRIDGE_CHECK_TRIGGER': ('twin', 'check-23'),
    'BRIDGE_CHECK_START': ('direct', 'started-second'),
    'BRIDGE_CHECK_SORT': ('twin', 'sort-4096-times-in-a-call'),
    'BRIDGE_CHECK_SORTED': ('twin', 'check-57'),
    'BRIDGE_CHECK_ACCESS': ('twin', 'check-55'),
    'BRIDGE_CHECK_SCRATCH_FIND': ('twin', 'check-77'),
    'BRIDGE_CHECK_SCRATCH_QUEUED': ('twin', 'sched-113'),
    'BRIDGE_CHECK_SCRATCH_HOLDERS': ('twin', 'ref-11'),
    'BRIDGE_CHECK_SCRATCH_CLONE': ('twin', 'ref-12'),
    'BRIDGE_CHECK_LISTED': ('twin', 'ref-13'),
    'BRIDGE_CHECK_LIST': ('twin', 'list-11'),
    'BRIDGE_CHECK_SCRATCH_LIST': ('twin', 'list-12'),
    'BRIDGE_CHECK_NO_LIST': ('twin', 'list-14'),
    'BRIDGE_CHECK_HEAP': ('host', 'list-raw-30'),
    'BRIDGE_CHECK_MESSAGE': ('twin', 'post-12'),
    'BRIDGE_CHECK_REMOVED': ('twin', 'leave-11'),
    'BRIDGE_CHECK_KEY': ('direct', 'key-none'),
}
FAILED = re.compile(r'the module failed a check: (.*?)(;.*?)?( \d+ \d+)?$', re.M)
# The checks whose input runs on one system only: the system, as sys.platform gives it.
ONLY = {'BRIDGE_CHECK_KEY': 'darwin'}
# The checks of include/bridge_check.h that only BB-Wasm makes, each with the reason BB-Native does not.
WASM = {
    'BRIDGE_CHECK_BUFFER': 'a module of BB-Native has no memory of its own to bound a buffer',
    'BRIDGE_CHECK_PRIVATE': 'a module of BB-Native writes the private memory with no accessor',
    'BRIDGE_CHECK_SCRATCH_ROOM': 'bridge_native_lend and bridge_native_put give 0 for a take past the room',
}
# The checks that tests/nest triggers for each seed: the nest rule claims the text of each from the same table.
NEST = {'BRIDGE_CHECK_UNKNOWN', 'BRIDGE_CHECK_FIND', 'BRIDGE_CHECK_QUEUED', 'BRIDGE_CHECK_HOLDERS', 'BRIDGE_CHECK_CLONE',
    'BRIDGE_CHECK_RESIZE', 'BRIDGE_CHECK_SEND'}


def read_ids(root):
    """Returns the enum names of the checks by id: BRIDGE_CHECK_UNKNOWN is the id 0. The count is not an id."""
    text = (root / 'include/bridge_check.h').read_text()
    body = text.split('enum bridge_check : uint32_t {')[1].split('};')[0]
    return [n for n in re.findall(r'(BRIDGE_CHECK\w*)', body) if n != 'BRIDGE_CHECKS']


def read_names(root):
    """Returns the texts of BRIDGE_CHECK_TEXTS, in the order of the ids. Adjacent strings make one text."""
    text = (root / 'include/bridge_check.h').read_text()
    body = text.split('#define BRIDGE_CHECK_TEXTS')[1].split('#endif')[0]
    texts = ['']
    for string, comma in re.findall(r'"([^"]*)"|(,)', body):
        if comma:
            texts.append('')
        texts[-1] += string
    return texts


def start_host(path, host, inputs):
    """Starts one host on the inputs, and returns the process and the text it reads."""
    given = ''.join(i + (' --raw' if host == 'twin' else '') + '\n' for i in inputs)
    return subprocess.Popen([path], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL, text=True), given


def run_hosts(programs, inputs):
    """Runs the hosts at the same time, each once on its inputs, and returns the output of each input."""
    started = {h: start_host(programs[h], h, inputs[h]) for h in programs}
    runs = {}
    for host, (process, given) in started.items():
        text, _ = process.communicate(given, timeout=100)
        print('%s ran %d inputs' % (Path(programs[host]).stem, len(inputs[host])), flush=True)
        runs[host] = dict(zip(inputs[host], re.split(r'^status -?\d+\n', text, flags=re.M)))
    return runs


def held(output, name):
    """Returns 1 when the first failed check of the output has the text. A later check can follow from it."""
    found = [m.group(1) for m in FAILED.finditer(output)]
    return int(len(found) > 0 and found[0] == name), found


def main(argv):
    root, seed = Path(argv[1]), int(argv[2])
    programs = dict(zip(('twin', 'host', 'direct'), argv[3:6]))
    ids, names = read_ids(root), read_names(root)
    order = list(range(len(ids)))
    random.Random(seed).shuffle(order)
    if '--swap' in argv:
        a, b = [i for i in order if ids[i] in TRIGGERS and ids[i] not in ONLY][:2]
        names[a], names[b] = names[b], names[a]
    if len(names) != len(ids) or set(ids) - set(TRIGGERS) - set(WASM) - NEST:
        print('the check-text rule has no input for: %s' % sorted(set(ids) - set(TRIGGERS) - set(WASM) - NEST))
        return 1
    runs = run_hosts(programs, {h: [TRIGGERS[ids[i]][1] for i in order if ids[i] in TRIGGERS and TRIGGERS[ids[i]][0] == h]
        for h in programs})
    bad = 0
    for i in order:
        if ids[i] in WASM:
            print('skipped id %d %s: a check of BB-Wasm only, as %s' % (i, ids[i], WASM[ids[i]]))
            continue
        if ids[i] in NEST:
            print('skipped id %d %s: the nest rule triggers it and claims its text' % (i, ids[i]))
            continue
        host, given = TRIGGERS[ids[i]]
        if ONLY.get(ids[i], sys.platform) != sys.platform:
            print('skipped id %d %s: its input runs on %s only' % (i, ids[i], ONLY[ids[i]]))
            continue
        ok, found = held(runs[host].get(given, ''), names[i])
        bad += 1 - ok
        print('%s id %d %s: %s %s: %s' % ('held' if ok else 'FAILED', i, ids[i], host, given, found))
    print('the check-text rule %s for seed %d: %d ids' % ('held' if not bad else 'failed', seed, len(ids)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
