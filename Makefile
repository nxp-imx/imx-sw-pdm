CLANGCC ?= clang
CLANGCXX ?= clang++
ReleaseDirectories := release

default:  | ReleaseDirectories
	make -C pdmToPcm_simd -f module.mk  CLANGCC="$(CLANGCC)" CLANGCXX="$(CLANGCXX)"
	ln -sf libimxswpdm.so.1 release/libimxswpdm.so
	make -C test

ReleaseDirectories:
	mkdir -p release

clean:
	make -C pdmToPcm_simd -f module.mk clean
	make -C test clean
	rm -rf release
