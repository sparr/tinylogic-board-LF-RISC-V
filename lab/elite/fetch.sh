#!/bin/sh
# Fetch the sources the port builds from, into this directory (both are gitignored):
#   newkind/      Elite: The New Kind, at a fixed commit, with patches/*.patch applied
#   compiler-rt/  LLVM compiler-rt's builtins (soft float), at a fixed release
set -e
cd "$(dirname "$0")"
NEWKIND_COMMIT=847521462059a116ca82c80098010331e510a638
LLVM_TAG=llvmorg-18.1.8
if [ ! -d newkind ]; then
    git clone -q https://github.com/fesh0r/newkind.git newkind
    git -C newkind -c advice.detachedHead=false checkout -q "$NEWKIND_COMMIT"
    for p in patches/*.patch; do git -C newkind apply "../$p"; done
fi
if [ ! -d compiler-rt ]; then
    git -c advice.detachedHead=false clone -q --depth 1 --branch "$LLVM_TAG" --filter=blob:none --sparse \
        https://github.com/llvm/llvm-project.git compiler-rt
    git -C compiler-rt sparse-checkout set compiler-rt/lib/builtins
fi
