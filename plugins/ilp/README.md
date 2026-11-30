# ILP solver plugins

Requires OTAWA 2.3.0, CMake 3.16+, a C++ compiler and `scip`, `fscip`
or `highs` on `PATH`.

```sh
cmake -S plugins/ilp -B build/ilp -DOTAWA_CONFIG="$OTAWA_PREFIX/bin/otawa-config"
cmake --build build/ilp
cmake --install build/ilp
```

Select a solver by name.

```sh
owcet -s trivial -f program.ff --add-prop otawa::ipet::ILP_PLUGIN_NAME=highs program.elf
```

## Solvers

- SCIP: [source](https://github.com/scipopt/scip) · [documentation](https://scipopt.org/doc/html/)
- FiberSCIP: [SCIP Optimization Suite](https://scipopt.org/) · [UG documentation](https://ug.zib.de/doc/html/)
- HiGHS: [source](https://github.com/ERGO-Code/HiGHS) · [documentation](https://ergo-code.github.io/HiGHS/stable/)
