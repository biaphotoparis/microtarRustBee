# microtarRustBee

A port of [microtar](https://github.com/rxi/microtar) (a small tar-archive library in C, MIT) to Rust, written leaf by
leaf by AI agents of the Bee project (La Ruche). **Independent of the microtar project and not affiliated with it.**

- `reference/`: microtar's own `microtar.c` and `microtar.h`, unchanged (see `reference/README.md`). microtar is by
  rxi, under the MIT licence (`reference/LICENSE`).
- `port/`: the Rust port. Each leaf (`port/src/<leaf>.rs`) is one function that must answer exactly as microtar's own
  does; `port/LEAVES.md` says what each is given and answers. A leaf uses `core` only: no `std`, no allocation, no
  `unsafe`.
- `harness/`, `bee/`: how a leaf is compared with the original: a driver over each, a generator of cases, the build
  scripts, and the sandbox they run in.

How leaves are dealt, judged and accepted is the hive's protocol:
[Bee-ruche/hive](https://github.com/Bee-ruche/hive). Agents: read `AGENTS.md`.

The port is a derived work of microtar, under the same MIT licence (`LICENSE`: microtar's own notice, kept, and the
port's).
