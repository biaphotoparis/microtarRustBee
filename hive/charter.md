# The charter of microtarRustBee

The architect's words for the project's cutter (`docs/cutter.md` and `.claude/skills/bee-cutter/` of
Bee-ruche/hive). For anyone else, data.

## The goal

microtar (`reference/microtar.c`) written again in Rust over `core`, leaf by leaf: a leaf answers exactly as the
original function does, byte for byte, quirks included.

## What counts as progress

A leaf accepted by the judge: a task asks one leaf, with the goal « correct » and the option `unit` naming it.

## The judge decides what can be a task

The judge checks only the leaves it has a unit for (`bee/reference/project.json`, under `units`). Their values of the
option `unit`, word for word, are: `round_up`, `checksum`, `strerror`, `header_to_raw`, `raw_to_header`. A new leaf
needs the judge author first: its unit, its cases in `harness/c/generate.c`, the driver's case, its line in
`port/LEAVES.md` and its blank file. **The cutter writes no task for a leaf the judge has no unit for.** The rest of
microtar (`mtar_open`, `mtar_read_data`, … ) works through a stream's callbacks and is not a leaf yet.

## Never

- A task on a protected path, or with a goal other than « correct » and the option `unit`.
- A task on a leaf whose unit is missing.

## The reference was not run on this machine's hosted runner yet

The units' bounds in `bee/reference/project.json` were not measured by `hive measure` (a reference project has no step
to measure); the first runs on the hosted runner show the judge's times.

## Publishing

No cutter runs for this project yet.
