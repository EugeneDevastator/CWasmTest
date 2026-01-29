set PATH=%CD%\clang+llvm-21.1.8-x86_64-pc-windows-msvc\bin;%PATH%
clang --target=wasm32 -O2 -nostdlib -Wl,--no-entry -Wl,--export-dynamic -o nodes.wasm nodes.c

