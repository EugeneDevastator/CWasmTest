curl -L https://github.com/llvm/llvm-project/releases/download/llvmorg-21.1.8/clang+llvm-21.1.8-x86_64-pc-windows-msvc.tar.xz -o clang.tar.xz
tar -xf clang.tar.xz
set PATH=%CD%\clang+llvm-21.1.8-x86_64-pc-windows-msvc\bin;%PATH%
clang --version