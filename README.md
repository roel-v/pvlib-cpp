# pvlib-cpp

pvlib-cpp **0.16.1.1** is an independent C++20 port of [pvlib-python 0.16.1](https://github.com/pvlib/pvlib-python/tree/v0.16.1) for photovoltaic system modelling. It follows the Python function names, defaults and numerical behaviour as closely as possible.

- Calculate solar position, irradiance and cell temperature.
- Model tracking, shading, system losses and DC-to-AC conversion.
- Run a complete simulation for one or more arrays without Python.

The offline test suite passes on **MSVC, GCC and Clang**. The [test ledger](tests/upstream/README.md) accounts for all 1,477 passing upstream cases, including 75 documented exclusions.

[Build and usage](docs/guide.md) · [Example](examples/modelchain.cpp) · [Port status](docs/port-status.md) · [BSD-3-Clause license](LICENSE) · [Third-party notices](THIRD_PARTY.md)

**Release numbering.** The first three numbers match the pvlib-python version. The fourth counts pvlib-cpp releases for that version, starting at 1. For example, the next release targeting 0.16.1 is 0.16.1.2. The first release targeting 0.16.2 will be 0.16.2.1.
