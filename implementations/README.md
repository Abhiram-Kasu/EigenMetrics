# Implementations

Each comparison has its own CMake project and `src/main.cpp`:

- `householderqr_vs_randcolpivhouseholderqr`
- `fullpivhouseholderqr_vs_colpivhouseholderqr`
- `fullpivlu_vs_completeorthogonaldecomposition`
- `jacobisvd_vs_bdcsvd`
- `colpivhouseholderqr_vs_llt`

Each project requires a compatible C++23 compiler as well.

To build and run a comparison from the repository root, for example:

```sh
git submodule update --init --recursive
cmake -S implementations/jacobisvd_vs_bdcsvd \
  -B implementations/jacobisvd_vs_bdcsvd/build -DCMAKE_BUILD_TYPE=Release
cmake --build implementations/jacobisvd_vs_bdcsvd/build
./implementations/jacobisvd_vs_bdcsvd/build/jacobisvd_vs_bdcsvd
```
