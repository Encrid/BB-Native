# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import concurrent.futures
import hashlib
import importlib.util
import json
import os
import re
import subprocess
import sys
import tempfile
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / '.toolchain' / 'tools'
READERS = {'bridge_native_find_value': 2, 'bridge_native_get_single': 1, 'bridge_native_get_cells': 1,
           'bridge_native_get_sparse_index': 1, 'bridge_native_get_bits': 1}
OFFSETS = {'bridge_native_find_value', 'bridge_native_put', 'bridge_native_lend', 'bridge_native_get_free'}
COPIES = {'memcpy', 'memmove', 'memset'}
CASTS = {'ImplicitCastExpr', 'ParenExpr', 'CStyleCastExpr', 'ConstantExpr', 'ExprWithCleanups'}
DROPPED = {'-c', '-MD', '-MMD'}
DROPPED_WITH_VALUE = {'-o', '-MF', '-MT', '-MQ'}
MOST_UNROLL = 256
TESTS = {'==': lambda a, b: a == b, '!=': lambda a, b: a != b, '<': lambda a, b: a < b, '>': lambda a, b: a > b,
         '<=': lambda a, b: a <= b, '>=': lambda a, b: a >= b, '||': lambda a, b: a or b,
         '&&': lambda a, b: a and b, '|': lambda a, b: a | b, '&': lambda a, b: a & b}
STATEMENT = {'add_system': {'name': 0, 'terms': 4, 'term_count': 5, 'changes': 6, 'change_count': 7},
             'observe': {'name': 0, 'terms': 3, 'term_count': 4, 'changes': 5, 'change_count': 6},
             'entry': {'name': 0, 'phase': 1, 'terms': 3, 'term_count': 4, 'changes': 5, 'change_count': 6}}
DECLARATION = {'name': 0, 'storage': 8}


def toolchain_fetch():
    sys.path.insert(0, str(TOOLS))
    spec = importlib.util.spec_from_file_location('fetch', TOOLS / 'fetch.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def found_zig():
    zig_config = tomllib.loads((ROOT / '.toolchain' / 'toolchain.toml').read_text(encoding='utf-8'))['zig']
    zig = toolchain_fetch().zig_found(zig_config)
    if not zig:
        sys.exit('bridge_use: zig %s is neither fetched nor on the path' % zig_config['version'])
    return zig


def syntax_args(arguments):
    rest = arguments[2:] if arguments[1:2] == ['cc'] else arguments[1:]
    kept, target, skip = [], [], None
    for arg in rest:
        if skip:
            (target if skip == '-target' else []).extend([skip, arg])
            skip = None
        elif arg in DROPPED_WITH_VALUE or arg == '-target':
            skip = arg
        elif arg.startswith(('-target=', '--target=', '-mcpu=')):
            target.append(arg)
        elif arg not in DROPPED:
            kept.append(arg)
    return kept, target


def quoted(text):
    return [re.sub(r'\\(.)', r'\1', t) for t in re.findall(r'"((?:[^"\\]|\\.)*)"', text)]


def system_flags(zig, target, known):
    key = tuple(target)
    if key not in known:
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder, 'empty.c')
            source.write_text('', encoding='utf-8')
            done = subprocess.run([zig, 'cc', '-###'] + target + ['-c', str(source), '-o', str(source) + '.o'],
                                  cwd=ROOT, capture_output=True, text=True, encoding='utf-8', errors='replace')
        words, flags = quoted(done.stderr), ['-nostdinc']
        for k, word in enumerate(words[:-1]):
            if word == '-triple':
                flags.append('--target=' + words[k + 1])
            elif word in ('-isystem', '-internal-isystem', '-internal-externc-isystem'):
                flags.extend(['-isystem', str((ROOT / words[k + 1]).resolve())])
            elif word.startswith('-D') and len(word) > 2:
                flags.append(word)
        known[key] = flags
    return known[key]


def run(command, entry):
    return subprocess.run(command, cwd=entry['directory'], capture_output=True, text=True, encoding='utf-8',
                          errors='replace')


def depends_on(zig, flags, entry):
    done = run([zig, 'clang', '-M'] + flags, entry)
    if done.returncode:
        return None
    words = done.stdout.replace('\\\n', ' ').split(':', 2)[-1].replace('\\ ', '\0').split()
    return sorted({str(Path(entry['directory'], w.replace('\0', ' ')).resolve()) for w in words})


def enums_of(node):
    values, at = {}, -1
    for constant in kids(node):
        if constant.get('kind') != 'EnumConstantDecl':
            continue
        given = find_all(constant, lambda n: n.get('kind') == 'ConstantExpr' and 'value' in n)
        at = int(given[0]['value']) if given else at + 1
        values[constant['name']] = at
    return values


class Tracker:

    def __init__(self, file='', line=0):
        self.file, self.line = file, line

    def bare(self, loc):
        for part in ([loc.get('spellingLoc'), loc.get('expansionLoc')] if 'expansionLoc' in loc else [loc]):
            if part:
                self.file = part.get('file', self.file)
                self.line = part.get('line', self.line)

    def see(self, node):
        self.bare(node.get('loc') or {})
        place = (self.file, self.line)
        for end in ('begin', 'end'):
            self.bare((node.get('range') or {}).get(end) or {})
        return place

    def pass_over(self, node):
        stack = [node]
        while stack:
            n = stack.pop()
            self.see(n)
            stack.extend(reversed(kids(n)))


def pruned(tree, own):
    kept, enums, tracker = [], {}, Tracker()
    for node in kids(tree):
        start = [tracker.file, tracker.line]
        file, _ = tracker.see(node)
        for child in kids(node):
            tracker.pass_over(child)
        if node.get('kind') == 'EnumDecl':
            enums.update(enums_of(node))
        elif own(file) and node.get('kind') in ('VarDecl', 'FunctionDecl'):
            kept.append([start, node])
    return {'enums': enums, 'nodes': kept}


def tree_of(zig, entry, known, own, cache):
    args = entry.get('arguments') or entry['command'].split()
    kept, target = syntax_args(args)
    flags = system_flags(zig, target, known) + kept
    files = depends_on(zig, flags, entry)
    key = None
    if files is not None:
        digest = hashlib.sha256(json.dumps([flags, entry['directory'], sorted(own)]).encode())
        digest.update(Path(__file__).read_bytes())
        for file in files:
            digest.update(file.encode() + Path(file).read_bytes())
        key = cache / (digest.hexdigest() + '.json')
        if key.is_file():
            return json.loads(key.read_text(encoding='utf-8')), None
    done = run([zig, 'clang', '-fsyntax-only', '-Xclang', '-ast-dump=json'] + flags, entry)
    if done.returncode:
        return None, 'bridge_use: %s gives no syntax tree: %s' % (entry['file'], done.stderr.strip()[:2000])
    tree = pruned(json.loads(done.stdout), lambda f: bool(f) and str(Path(f).resolve().parent) in own)
    if key:
        cache.mkdir(parents=True, exist_ok=True)
        key.write_text(json.dumps(tree), encoding='utf-8')
    return tree, None


def strip(node):
    while node and node.get('kind') in CASTS and node.get('inner'):
        node = node['inner'][0]
    return node


def kids(node):
    return [c for c in node.get('inner', []) if isinstance(c, dict)] if node else []


def find_all(node, test):
    found, stack = [], [node]
    while stack:
        n = stack.pop()
        if test(n):
            found.append(n)
        stack.extend(reversed(kids(n)))
    return found


def callee(call):
    head = strip(kids(call)[0]) if kids(call) else None
    if head and head.get('kind') == 'DeclRefExpr' and head.get('referencedDecl', {}).get('kind') == 'FunctionDecl':
        return 'call', head.get('referencedDecl', {}).get('name')
    if head and head.get('kind') == 'MemberExpr':
        return 'entry', head.get('name')
    return 'pointer', None


class Scope:
    def __init__(self, parent=None, names=None):
        self.parent, self.names = parent, dict(names or {})

    def find(self, name):
        scope = self
        while scope:
            if name in scope.names:
                return scope.names[name]
            scope = scope.parent
        return None


class Module:
    def __init__(self):
        self.functions, self.enums, self.statics, self.locals = {}, {}, set(), set()
        self.table, self.edits = {}, {}
        self.top = Scope()

    def add(self, tree):
        self.enums.update(tree['enums'])
        for start, node in tree['nodes']:
            kind = node.get('kind')
            if kind == 'VarDecl':
                self.statics.add(node['name'])
                if kids(node) and node['name'] not in self.top.names:
                    self.top.names[node['name']] = (kids(node)[-1], None)
            if kind == 'FunctionDecl' and any(c.get('kind') == 'CompoundStmt' for c in kids(node)):
                self.functions[node['name']] = (node, start)

    def value(self, node, scope):
        node = strip(node)
        kind = node.get('kind') if node else None
        if kind == 'IntegerLiteral':
            return int(node['value'])
        if kind == 'CXXBoolLiteralExpr':
            return int(bool(node['value']))
        if kind == 'StringLiteral':
            return node['value'][1:-1]
        if kind in ('InitListExpr', 'CompoundLiteralExpr'):
            return ('list', node if kind == 'InitListExpr' else strip(kids(node)[0]), scope, 0)
        if kind == 'BinaryOperator' and node.get('opcode') == '/' and all(
                strip(k).get('kind') == 'UnaryExprOrTypeTraitExpr' for k in kids(node)):
            sized = re.search(r'\[(\d+)\]$', kids(strip(kids(node)[0]))[0].get('type', {}).get('qualType', '')
                              if kids(strip(kids(node)[0])) else '')
            return int(sized.group(1)) if sized else None
        if kind == 'ConditionalOperator':
            test = self.value(kids(node)[0], scope)
            return self.value(kids(node)[1 if test else 2], scope) if isinstance(test, int) else None
        if kind == 'BinaryOperator' and node.get('opcode') in TESTS:
            left, right = self.value(kids(node)[0], scope), self.value(kids(node)[1], scope)
            return int(TESTS[node['opcode']](left, right)) if isinstance(left, int) and isinstance(right, int) \
                else None
        if kind == 'BinaryOperator' and node.get('opcode') in ('+', '-', '*'):
            left, right = self.value(kids(node)[0], scope), self.value(kids(node)[1], scope)
            if isinstance(left, int) and isinstance(right, int):
                return {'+': left + right, '-': left - right, '*': left * right}[node['opcode']]
            if isinstance(left, tuple) and left[0] == 'list' and isinstance(right, int) and node['opcode'] != '*':
                return left[:3] + (left[3] + (right if node['opcode'] == '+' else -right),)
            return None
        if kind == 'UnaryOperator' and node.get('opcode') == '&':
            return self.value(kids(node)[0], scope)
        if kind == 'DeclRefExpr':
            ref = node.get('referencedDecl', {})
            if ref.get('kind') == 'EnumConstantDecl':
                return self.enums.get(ref['name'])
            held = scope.find(ref.get('name')) if scope else None
            held = self.top.find(ref.get('name')) if held is None else held
            if held is None:
                return self.table.get(ref.get('name'), ('ref', ref.get('name')))
            if isinstance(held, tuple) and len(held) == 2 and isinstance(held[0], dict):
                return self.value(held[0], held[1])
            return held
        if kind == 'MemberExpr':
            base = self.value(kids(node)[0], scope)
            if not isinstance(base, tuple) or base[0] != 'ref':
                return None
            key = '%s.%s' % (base[1], node['name'])
            return self.table.get(key, ('ref', key))
        if kind == 'ArraySubscriptExpr':
            base, at = self.value(kids(node)[0], scope), self.value(kids(node)[1], scope)
            if not isinstance(at, int) or not isinstance(base, tuple):
                return None
            if base[0] == 'list':
                items = kids(base[1])
                at += base[3]
                return self.value(items[at], base[2]) if at < len(items) else None
            key = '%s[%d]' % (base[1], at)
            return self.table.get(key, ('ref', key))
        return None

    def value_node(self, node, scope):
        node = strip(node)
        while node and node.get('kind') == 'DeclRefExpr':
            ref = node.get('referencedDecl', {})
            if ref.get('kind') == 'FunctionDecl':
                return ref.get('name')
            held = scope.find(ref.get('name')) if scope else None
            if not (isinstance(held, tuple) and len(held) == 2 and isinstance(held[0], dict)):
                return None
            node, scope = strip(held[0]), held[1]
        return None

    def items(self, node, scope, count=None):
        found = self.value(node, scope)
        if not isinstance(found, tuple) or found[0] != 'list':
            return []
        items = kids(found[1])[found[3]:]
        items = items[:count] if isinstance(count, int) else items
        return [(item, found[2], (id(found[1]), found[3] + k)) for k, item in enumerate(items)]

    def field(self, item, scope, place, at, name):
        if (place, name) in self.edits:
            return self.edits[(place, name)]
        parts = kids(item)
        return self.value(parts[at], scope) if len(parts) > at else None

    def name_of_slot(self, slot, names):
        return names[slot] if isinstance(slot, int) and slot < len(names) else str(slot)


def unrolled(module, node, scope):
    parts = node.get('inner', [])
    if len(parts) != 5:
        return None
    first, cond, step = parts[0], parts[2], parts[3]
    var = find_all(first, lambda n: n.get('kind') == 'VarDecl')
    if not var or not cond or cond.get('opcode') != '<' or step.get('kind') != 'UnaryOperator':
        return None
    start, end = module.value(kids(var[0])[0], scope) if kids(var[0]) else None, module.value(kids(cond)[1], scope)
    if not isinstance(start, int) or not isinstance(end, int) or end - start > MOST_UNROLL:
        return None
    return var[0]['name'], range(start, end), parts[4]


def taken(module, node, scope):
    parts = kids(node)
    if node.get('hasInit') or node.get('hasVar') or len(parts) < 2:
        return None
    test = module.value(parts[0], scope)
    if not isinstance(test, int):
        return None
    branches = parts[1:3] if node.get('hasElse') else parts[1:2] + [None]
    return parts[0], branches[0 if test else 1], branches[1 if test else 0]


def visit_body(module, node, scope, visit, tracker):
    if not isinstance(node, dict):
        return
    place = tracker.see(node)
    if node.get('kind') == 'VarDecl':
        module.locals.add(node.get('name'))
    if node.get('kind') == 'VarDecl' and kids(node):
        scope.names[node['name']] = (kids(node)[-1], scope)
        if node.get('storageClass') == 'static':
            module.statics.add(node['name'])
    loop = unrolled(module, node, scope) if node.get('kind') == 'ForStmt' else None
    if loop:
        name, steps, body = loop
        for part in node.get('inner', [])[:4]:
            tracker.pass_over(part)
        start = (tracker.file, tracker.line)
        for k in steps:
            tracker.file, tracker.line = start
            visit_body(module, body, Scope(scope, {name: k}), visit, tracker)
        return
    branch = taken(module, node, scope) if node.get('kind') == 'IfStmt' else None
    if branch:
        test, runs, dead = branch
        tracker.pass_over(test)
        for part in node.get('inner', [])[1:]:
            if part is runs:
                visit_body(module, part, scope, visit, tracker)
            else:
                tracker.pass_over(part)
        return
    if visit(node, scope, place) is False:
        for child in kids(node):
            tracker.pass_over(child)
        return
    for child in kids(node):
        visit_body(module, child, scope, visit, tracker)


def bound_scope(module, called, args, scope):
    node = module.functions[called][0]
    params = [c.get('name') for c in kids(node) if c.get('kind') == 'ParmVarDecl']
    return Scope(None, {p: (a, scope) for p, a in zip(params, args)})


def statement_of(module, node, scope):
    found = module.value(node, scope)
    if isinstance(found, tuple) and found[0] == 'list':
        return kids(found[1]), found[2]
    return [], None


def put_value(module, node, scope):
    node = strip(node)
    if node and node.get('kind') == 'CallExpr' and callee(node)[1] in ('bridge_native_put', 'bridge_native_put_slots'):
        return kids(node)[2], scope
    return node, scope


def read_statement(module, fields, scope, kind):
    at = STATEMENT[kind]
    field = lambda key: put_value(module, fields[at[key]], scope) if len(fields) > at[key] else (None, scope)
    name = module.value(*field('name'))
    if kind == 'entry' and module.value(*field('phase')) is None:
        kind = 'observe'
    def listed(key, count_key):
        count = module.value(*field(count_key))
        items = module.items(*field(key), count)
        return items if isinstance(count, int) and len(items) == count else None

    terms, changes = listed('terms', 'term_count'), listed('changes', 'change_count')
    if terms is not None:
        terms = {module.field(t, inner, place, 0, 'slot'): module.field(t, inner, place, 1, 'access')
                 for t, inner, place in terms}
    if changes is not None:
        changes = {module.value(item, inner) for item, inner, _ in changes}
    return {'name': name, 'terms': terms, 'changes': changes, 'kind': kind}


def read_init(module):
    names, storage, systems = [], [], []

    def declare(fields, scope):
        name = module.value(*put_value(module, fields[0], scope)) if fields else None
        if name not in names:
            names.append(name)
            storage.append(module.value(fields[DECLARATION['storage']], scope)
                           if len(fields) > DECLARATION['storage'] else None)
        return names.index(name)

    def visit(node, scope, _):
        kind = node.get('kind')
        if kind == 'BinaryOperator' and node.get('opcode') == '=':
            target, source = kids(node)
            calls = find_all(source, lambda n: n.get('kind') == 'CallExpr' and callee(n) == ('entry', 'declare'))
            if calls and len(kids(calls[0])) > 2:
                slot = declare(statement_of(module, put_value(module, kids(calls[0])[2], scope)[0], scope)[0],
                               scope)
                key = module.value(target, scope)
                if isinstance(key, tuple) and key[0] == 'ref':
                    module.table[key[1]] = slot
                return False
            edited = strip(target)
            if edited and edited.get('kind') == 'MemberExpr' and strip(kids(edited)[0]).get('kind') == 'ArraySubscriptExpr':
                cell = strip(kids(edited)[0])
                array, at = module.value(kids(cell)[0], scope), module.value(kids(cell)[1], scope)
                if isinstance(array, tuple) and array[0] == 'list' and isinstance(at, int):
                    module.edits[((id(array[1]), array[3] + at), edited['name'])] = module.value(source, scope)
        if kind != 'CallExpr':
            return True
        how, called = callee(node)
        args = kids(node)[1:]
        if how == 'entry' and called == 'declare' and len(args) > 1:
            declare(statement_of(module, put_value(module, args[1], scope)[0], scope)[0], scope)
            return False
        if how == 'entry' and called in ('add_system', 'observe') and len(args) > 1:
            fields, inner = statement_of(module, put_value(module, args[1], scope)[0], scope)
            systems.append(read_statement(module, fields, inner or scope, called))
            return False
        if how == 'call' and called == 'bridge_native_add_entry' and len(args) > 1:
            fields, inner = statement_of(module, args[1], scope)
            systems.append(read_statement(module, fields, inner or scope, 'entry'))
            return False
        if how == 'call' and called in module.functions:
            visit_body(module, module.functions[called][0], bound_scope(module, called, args, scope), visit,
                       Tracker(*module.functions[called][1]))
        return True

    if 'bridge_init' in module.functions:
        node, start = module.functions['bridge_init']
        visit_body(module, node, Scope(), visit, Tracker(*start))
    return names, storage, systems


def is_held_type(kind, pointer=False):
    kind = kind.rstrip()
    if kind.endswith('*'):
        return True
    return not pointer and kind.split()[-1:] in (['uint32_t'], ['uint64_t'], ['int'], ['unsigned'], ['size_t'])


def is_pointer_lent(bytes_value):
    lent = find_all(bytes_value, lambda n: n.get('kind') == 'UnaryOperator' and n.get('opcode') == '&')
    if not lent:
        return False
    value = kids(lent[0])[0]
    while value.get('kind') == 'ParenExpr':
        value = kids(value)[0]
    return value.get('type', {}).get('qualType', '').rstrip().endswith('*')


class Reach:
    def __init__(self, module, forbid):
        self.module, self.forbid = module, set(forbid)

    def slots(self, args, at, scope):
        node = strip(args[at]) if len(args) > at else None
        if node and node.get('kind') == 'ConditionalOperator':
            if not isinstance(self.module.value(kids(node)[0], scope), int):
                return self.slots(kids(node), 1, scope) + self.slots(kids(node), 2, scope)
        return [self.module.value(node, scope) if node else None]

    def reads_of(self, node, scope, derived, seen):
        n = strip(node)
        kind = n.get('kind') if n else None
        if kind == 'DeclRefExpr':
            return set(derived.get(n.get('referencedDecl', {}).get('name'), set()))
        if kind == 'BinaryOperator' and n.get('opcode') in ('+', '-'):
            return self.reads_of(kids(n)[0], scope, derived, seen) | self.reads_of(kids(n)[1], scope, derived, seen)
        if kind == 'ConditionalOperator':
            return self.reads_of(kids(n)[1], scope, derived, seen) | self.reads_of(kids(n)[2], scope, derived, seen)
        if kind == 'UnaryOperator' and n.get('opcode') == '&':
            return self.reads_of(kids(n)[0], scope, derived, seen)
        if kind in ('ArraySubscriptExpr', 'MemberExpr'):
            return self.reads_of(kids(n)[0], scope, derived, seen)
        if kind != 'CallExpr':
            return set()
        how, called = callee(n)
        if how == 'call' and called in READERS:
            return set(self.slots(kids(n)[1:], READERS[called], scope))
        pointer = n.get('type', {}).get('qualType', '').rstrip().endswith('*')
        if how == 'call' and pointer and called in self.module.functions and called not in seen:
            inner = bound_scope(self.module, called, kids(n)[1:], scope)
            return {slot for op in self.ops(called, inner, seen, None) if op['kind'] == 'return' for slot in op['slot']}
        return set()

    def ops(self, name, scope, seen, site):
        if name in seen or name not in self.module.functions:
            return []
        seen = seen | {name}
        node, start = self.module.functions[name]
        out, derived = [], {}

        def add(kind, slot, where, what):
            out.append({'kind': kind, 'slot': slot, 'where': site or where, 'at': where, 'what': what})

        def is_own_pointer(head, inner):
            base = base_node(head) if head else None
            if not base:
                return True
            ref = base.get('referencedDecl', {})
            return ref.get('kind') == 'ParmVarDecl' or inner.find(ref.get('name')) is not None \
                or ref.get('name') in self.module.statics or ref.get('name') in self.module.locals

        def base_node(target):
            target = strip(target)
            while target and target.get('kind') in ('MemberExpr', 'ArraySubscriptExpr', 'UnaryOperator'):
                target = strip(kids(target)[0])
            return target if target and target.get('kind') == 'DeclRefExpr' else None

        def base_of(target):
            base = base_node(target)
            return base.get('referencedDecl', {}).get('name') if base else None

        def written(target):
            base = base_node(target)
            if not base or not is_held_type(base.get('type', {}).get('qualType', ''), pointer=True):
                return set()
            return derived.get(base_of(target), set())

        def keep(name, node, source, inner):
            if is_held_type(node.get('type', {}).get('qualType', '')):
                derived[name] = self.reads_of(source, inner, derived, seen)

        def is_reference(source, inner):
            bare = strip(source)
            if bare and bare.get('kind') == 'CallExpr' and callee(bare)[1] in OFFSETS:
                return True
            pointer = '*' in source.get('type', {}).get('qualType', '')
            return pointer and bool(self.reads_of(source, inner, derived, seen))

        def assigned(target, source, inner, where):
            bare = strip(target)
            if bare and bare.get('kind') == 'DeclRefExpr':
                keep(bare['referencedDecl'].get('name'), bare, source, inner)
            base = base_of(target)
            if base in self.module.statics and (scope.find(base) is None or base in self.module.top.names) \
                    and is_reference(source, inner):
                add('kept', None, where, base)
            if bare and bare.get('kind') != 'DeclRefExpr':
                for slot in written(target):
                    add('write', slot, where, base)

        def visit(n, inner, where):
            kind = n.get('kind')
            if kind == 'VarDecl' and kids(n):
                keep(n['name'], n, kids(n)[-1], inner)
                if n.get('storageClass') == 'static' and is_reference(kids(n)[-1], inner):
                    add('kept', None, where, n['name'])
            if kind in ('BinaryOperator', 'CompoundAssignOperator') and n.get('opcode', '').endswith('=') \
                    and n.get('opcode') not in ('==', '!=', '<=', '>='):
                assigned(kids(n)[0], kids(n)[1], inner, where)
            if kind == 'UnaryOperator' and n.get('opcode') in ('++', '--'):
                for slot in written(kids(n)[0]):
                    add('write', slot, where, base_of(kids(n)[0]))
            if kind == 'ReturnStmt' and kids(n):
                add('return', self.reads_of(kids(n)[0], inner, derived, seen), where, None)
            if kind != 'CallExpr':
                return True
            how, called = callee(n)
            args = kids(n)[1:]
            if how == 'pointer':
                bound = self.module.value_node(kids(n)[0], inner) if kids(n) else None
                if bound in self.module.functions:
                    how, called = 'call', bound
            if how == 'pointer' and is_own_pointer(kids(n)[0] if kids(n) else None, inner):
                add('unresolved', None, where, 'a pointer')
            elif how == 'entry' and called in ('attach', 'detach'):
                for slot in self.slots(args, 2, inner):
                    add(called, slot, where, called)
            elif how == 'entry' and called == 'alloc':
                add('alloc', None, where, called)
            elif how == 'call' and called == 'bridge_native_attach':
                for slot in self.slots(args, 2, inner):
                    add('attach', slot, where, called)
                if len(args) > 3 and is_pointer_lent(args[3]):
                    add('attach-value', self.slots(args, 2, inner)[0], where, called)
            elif how == 'call' and called in READERS:
                for slot in self.slots(args, READERS[called], inner):
                    add('read', slot, where, called)
            elif how == 'call' and called in COPIES and args:
                for slot in written(args[0]):
                    add('write', slot, where, base_of(args[0]))
            elif how == 'call' and called in self.forbid:
                add('forbidden', None, where, called)
            elif how == 'call' and called in self.module.functions:
                for op in self.ops(called, bound_scope(self.module, called, args, inner), seen, site or where):
                    if op['kind'] != 'return':
                        out.append(op)
            return True

        visit_body(self.module, node, scope, visit, Tracker(*start))
        return out


def findings_of(module, names, storage, systems, reach):
    write = module.enums.get('BRIDGE_WRITE')
    table = module.enums.get('BRIDGE_TABLE')
    out = []
    for system in systems:
        title = system['name'] if isinstance(system['name'], str) else '?'
        for op in reach.ops('bridge_' + title, Scope(), set(), None):
            kind, slot, (file, line) = op['kind'], op['slot'], op['where']
            if op['at'] != op['where']:
                op['what'] = '%s (at %s:%s)' % (op['what'], Path(op['at'][0]).name, op['at'][1])
            name = module.name_of_slot(slot, names)
            known = isinstance(slot, int)
            if kind in ('attach', 'detach', 'read', 'write') and not known:
                out.append((file, line, 'unresolved', title, '*',
                            'the slot of a %s, which the tool cannot read' % op['what']))
            elif kind in ('attach', 'detach') and system['changes'] is None:
                out.append((file, line, 'unresolved', title, '*', 'the changes of %s, which the tool cannot read'
                            % title))
            elif kind in ('read', 'write') and system['terms'] is None:
                out.append((file, line, 'unresolved', title, '*', 'the terms of %s, which the tool cannot read'
                            % title))
            elif kind in ('attach', 'detach') and slot not in system['changes']:
                out.append((file, line, 'changes', title, name, '%s of %s, which is not among its changes'
                            % (kind, name)))
            elif kind == 'attach-value':
                out.append((file, line, 'attach-value', title, name, 'the value of the attach of %s is a pointer'
                            % name))
            elif kind == 'read' and slot not in system['terms']:
                out.append((file, line, 'reads', title, name, '%s of %s, which is not among its terms'
                            % (op['what'], name)))
            elif kind == 'write' and system['terms'].get(slot) != write:
                out.append((file, line, 'writes', title, name, 'a write through %s, read from %s with no term'
                            ' of BRIDGE_WRITE' % (op['what'], name)))
            elif kind == 'kept':
                out.append((file, line, 'kept', title, op['what'], 'a reference into the memory of Bridge, kept'
                            ' in %s' % op['what']))
            elif kind == 'alloc':
                out.append((file, line, 'alloc', title, '*', 'an alloc in a system or an observer'))
            elif kind == 'forbidden':
                out.append((file, line, 'forbidden', title, '*', 'a call of %s' % op['what']))
            elif kind == 'unresolved':
                out.append((file, line, 'unresolved', title, '*', 'a call through %s, which the tool cannot'
                            ' follow' % op['what']))
            if kind == 'read' and known and op['what'].startswith('bridge_native_find_value') \
                    and slot < len(storage) and storage[slot] not in (None, table):
                out.append((file, line, 'reader', title, name, 'bridge_native_find_value of %s, which is not kept'
                            ' in a table' % name))
    return out


def check_exceptions(exceptions):
    for e in exceptions:
        if not str(e.get('why', '')).strip():
            sys.exit('bridge_use: the exception of %s in %s gives no reason' % (e.get('rule'), e.get('system')))


def excepted(found, exceptions):
    _, _, rule, system, slot, _ = found
    return any(e.get('rule') == rule and e.get('system') == system and e.get('slot') in (slot, '*')
               for e in exceptions)


def check_module(trees, config):
    module = Module()
    for tree in trees:
        module.add(tree)
    names, storage, systems = read_init(module)
    reach = Reach(module, config.get('forbid', []))
    found = sorted(set(findings_of(module, names, storage, systems, reach)), key=lambda f: (f[0], f[1] or 0, f[2]))
    return [f for f in found if not excepted(f, config.get('exception', []))]


USAGE = ('usage: python tools/bridge_use.py <compile commands> [<config>]\n'
         '       python tools/bridge_use.py --source <source>... [--config <config>] -- <flag>...')


def sources_of(args):
    flags = args[args.index('--') + 1:] if '--' in args else []
    words = args[1:args.index('--')] if '--' in args else args[1:]
    config = words[words.index('--config') + 1] if '--config' in words[:-1] else None
    sources = [w for k, w in enumerate(words) if w != '--config' and (k == 0 or words[k - 1] != '--config')]
    if not sources:
        sys.exit(USAGE)
    entries = [{'directory': str(Path.cwd()), 'file': str(Path(s).resolve()), 'output': 'module',
                'arguments': ['zig', 'cc'] + flags + ['-c', str(Path(s).resolve())]} for s in sources]
    return entries, config, Path(tempfile.gettempdir()) / 'bridge_use'


def main(args):
    if not args:
        sys.exit(USAGE)
    if args[0] == '--source':
        entries, config, cache = sources_of(args)
    else:
        entries, config = json.loads(Path(args[0]).read_text(encoding='utf-8')), args[1] if len(args) > 1 else None
        cache = Path(args[0]).resolve().parent / 'bridge_use'
    config = tomllib.loads(Path(config).read_text(encoding='utf-8')).get('bridge', {}) if config else {}
    check_exceptions(config.get('exception', []))
    zig = found_zig()
    modules = {}
    for entry in entries:
        modules.setdefault(entry.get('output', ''), []).append(entry)
    own = {output: {str(Path(e['directory'], e['file']).resolve().parent) for e in group}
           for output, group in modules.items()}
    known = {}
    for entry in entries:
        system_flags(zig, syntax_args(entry.get('arguments') or entry['command'].split())[1], known)
    with concurrent.futures.ProcessPoolExecutor(os.cpu_count()) as pool:
        made = list(pool.map(tree_of, [zig] * len(entries), entries, [known] * len(entries),
                             [own[e.get('output', '')] for e in entries], [cache] * len(entries)))
    lines = [error for _, error in made if error]
    trees = {}
    for entry, (tree, _) in zip(entries, made):
        trees.setdefault(entry.get('output', ''), []).append(tree)
    for output in sorted(modules):
        if any(tree is None for tree in trees[output]):
            continue
        for file, line, rule, system, _, what in check_module(trees[output], config):
            lines.append('%s:%s: %s: %s: %s' % (file, line, rule, system, what))
    for line in lines:
        print(line)
    sys.exit(1 if lines else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
