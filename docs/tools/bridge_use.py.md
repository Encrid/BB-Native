# tools/bridge_use.py

This tool checks how the code of a native module uses Bridge, as far as a program can check it.
It reads the code from the syntax tree of clang. It gives each use that breaks a rule of Bridge, with its file and its line.
A rule that depends on what the code means is not checked here: a review reads it.

## Usage

`python tools/bridge_use.py <compile commands> [<config>]`

`python tools/bridge_use.py --source <source>... [--config <config>] -- <flag>...`

In the first form, `<compile commands>` is a file in the form of `compile_commands.json` of clang.
It is a list of entries, each with `directory`, `file`, and `arguments` or `command`.
Each entry also has `output`, the module that the source builds into.
The tool checks the sources of each module together, since a call can go from 1 file to another.
In the second form, the sources make 1 module, and the words after `--` are the flags of the compiler.
`<config>` is a TOML file with a table named `bridge`: *The config*.

The tool runs `zig clang -fsyntax-only -Xclang -ast-dump=json` on each source, with the arguments of its entry.
`zig clang` alone does not add the headers of the C library. So the tool takes them from `zig cc -###`, for each target.
It finds zig as `docs/tools/compile_one.py.md` tells.
It reads only the functions and the variables that the folders of the sources of the module define, and the enums of each header.

It prints 1 line for each use that breaks a rule and that no exception states. It exits with 1 if it printed a line, and else with 0.

## What it reads

- **The slots:** each `declare` that `init` makes, also in the functions that `init` calls.
  - The first type that a module declares is slot 0, and a type that it declares again keeps its slot: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#bridge_entries_t.
  - A slot that `init` keeps in a variable, a field or a cell of an array is read from there after.
- **The systems and the observers:** each `add_system`, `observe` and `bridge_native_add_entry` that `init` reaches.
  - The tool reads the name, the terms and the changes of each one. The system of a name runs the export `bridge_<name>`.
  - It also reads a field of a term that `init` writes after the array is made, as `term[0].slot = X`.
- **The values:** integers, enums, the operators of integers, comparisons and `? :`.
  - `sizeof` of an array over `sizeof` of 1 item gives the count of the array.
  - A list with an offset, as `changes + 1`, starts at that offset.
- **The calls:** each call that a system or an observer reaches, through the whole module.
  - A value that a function gets as an argument is followed into the function.
  - A callback that a caller gives as a named function of the module is followed as that call.
- **The branches:** an `if` whose test is a known value runs 1 branch only.
  - A `for` from a known start to a known bound runs each step with its index, up to 256 steps.
  - A slot that a test picks at run time, as `add ? ADD : LOAD`, is read as each of its branches.

What it cannot read, it prints as `unresolved`, so that no use is hidden:
- a slot that only the run knows, such as a slot kept in memory;
- a call through a pointer of the module that it cannot follow, such as a cell of a table of functions;
- a list of terms or of changes whose length it cannot read.

A pointer of a library, such as a function of Vulkan that volk loads, cannot reach the module. A call through it prints nothing.

## The rules

| Rule | A use that breaks it | Source |
| --- | --- | --- |
| `changes` | An `attach` or a `detach` that a system or an observer reaches, of a slot that is not in its `changes`. Bridge refuses it only on a path that runs. | https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#add_system and https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#attach-and-detach |
| `attach-value` | `BRIDGE_NATIVE_ATTACH` with a value of a pointer type. The macro lends only the bytes of the pointer. | `docs/extern/bridge_native.h.md`, *The value of an attach* |
| `reader` | `bridge_native_find_value` of a slot that the module declared with a storage other than `BRIDGE_TABLE`. It always gives 0 then. | `docs/extern/bridge_native_value.h.md` |
| `reads` | A read of a component whose slot is not in the terms of the system. The scheduler does not see it, so a system of another module can write the component at the same time. | https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#conflicts and https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge.h.md#bridge_run_phase |
| `writes` | A write through a pointer from a read of a slot that has no term of `BRIDGE_WRITE` in the system. | https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#rules |
| `alloc` | An `alloc` that a system or an observer reaches. Nothing frees its bytes while the module is loaded, and a full share fails the invocation. | https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#alloc |
| `kept` | A pointer from a read of storage, or an offset of `bridge_native_find_value` or of the scratch arena, stored in a variable of static storage. | https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#rules |
| `forbidden` | A call that the config of the project forbids in a system or an observer. | *The config* |
| `unresolved` | A use that the tool cannot read, as *What it reads* tells. | |

A read for the rule `reads` goes through `bridge_native_find_value`, `bridge_native_get_single` or a reader of `docs/extern/bridge_native_kept.h.md`.
For the rule `writes`, a pointer comes from a read only through its base. An index or a value that the code read from Bridge does not make it one.
For the rule `kept`, a pointer to the bytes of `alloc` is no fault. The bytes stay while the module is loaded: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#alloc.
The shared memory does not move while the world lives: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge.h.md#out-of-memory.

## The config

The table named `bridge` of the config holds:

| Key | Value |
| --- | --- |
| `forbid` | A list of names of functions that no system and no observer may reach, for example `["malloc", "qsort"]`. |
| `exception` | A list of tables, each with `rule`, `system`, `slot` and `why`. |

A use of the rule of an exception, in its system, of its slot, prints no line.
`slot` is the name of the component, for example `"game:Marked"`, or `"*"` for each slot.
`why` is the reason, and the tool refuses an exception with no reason.
A `reads` exception tells why the read cannot race: a pair of the deployment, a phase apart, or no other writer in that phase.
An `alloc` exception tells the bound of the growth of the share.

## The cache

The tool keeps the part of each tree that it reads. It keeps it in the folder `bridge_use` beside the compile commands, or in the temporary folder in the second form.
The key of an entry is a hash of the flags, of the tool, and of each file that the source includes, from `zig clang -M`.
A change of 1 of them makes a new entry.
It reads the trees in processes, 1 for each core.

## Messages

| Line | Cause |
| --- | --- |
| `<file>:<line>: <rule>: <system>: <what>` | A use that breaks a rule. |
| `usage: python tools/bridge_use.py <compile commands> [<config>]` | No compile commands and no source. |
| `bridge_use: zig <version> is neither fetched nor on the path` | zig is missing at the version that the toolchain names. |
| `bridge_use: <file> gives no syntax tree: <error>` | clang refused the source. The tool still checks the other modules. |
| `bridge_use: the exception of <rule> in <system> gives no reason` | An exception with an empty `why`. |

When a use is in a function that the system calls, `<what>` tells where, as `(at <file>:<line>)`. Then `<line>` is the call in the system.

## The cases

`tests/bridge_use/use_rules.c` is 1 module that keeps each rule. A define `BREAK_<rule>` breaks 1 rule at 1 place.
Each case of `tests/cases/native.toml` whose name starts with `bridge_use:` breaks 1 rule. Its false variant is the module with no define.
`tests/bridge_use/forbid.toml`, `excepted.toml` and `no_reason.toml` are the configs of the cases of the config.
