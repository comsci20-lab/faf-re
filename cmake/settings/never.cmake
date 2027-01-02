# Never, in any build of any system, or in none that is optimized (WHEN OPTIMIZED). The option of the chosen row of
# cmake/settings/processors.cmake is the one exception to the rows about processors, and a row that names an -mllvm switch the one for that.
#
# A row is a regular expression for one whole argument, what it would do, and arguments LIKE those that it is about: the
# check plants each of them at every run. An option of clang can stand behind /clang: too, which the reader adds. That the
# opposite of an option in the other files is not there, as -fstrict-aliasing for -fno-strict-aliasing, needs no row.

scfa_never("-(ffast-math|Ofast)|/fp:(fast|strict|contract)|-ffp-model=(fast|aggressive|strict)"
  "the compiler may compute other bits" LIKE -ffast-math -Ofast /fp:fast -ffp-model=fast)
scfa_never("-ffp-contract=(on|fast|fast-honor-pragmas)" "a product and a sum become one operation, which rounds once"
  LIKE -ffp-contract=on -ffp-contract=fast)
scfa_never("-f(un|no-un)?safe-math-optimizations|-f(associative|reciprocal|finite)-math(-only)?"
  "the compiler may compute other bits" LIKE -funsafe-math-optimizations -freciprocal-math -ffinite-math-only)
scfa_never("-fno-(signed-zeros|honor-nans|honor-infinities)|-fdenormal-fp-math.*|-ffp-exception-behavior=.*"
  "the compiler may compute other bits" LIKE -fno-signed-zeros -fdenormal-fp-math=preserve-sign)
scfa_never("-funsigned-char" "a char loses its sign, and the simulation reads its data wrong" LIKE -funsigned-char)
scfa_never("-m(arch|cpu|tune)=.*|-m(fma|avx.*|f16c|bmi2?)|/arch:.*"
  "a game for a processor that nobody chose does not start on an older one"
  LIKE -march=native -mcpu=apple-m4 -mfma -mavx2 /arch:AVX2)
# The name of a target can name a processor too. CMake gives each command the one of its toolchain file, so those pass:
# the plain 64-bit and 32-bit processors of the systems that the game is for.
set(SCFA_TARGETS "--target=((x86_64|i686|aarch64)-pc-windows-msvc|(aarch64|x86_64)-none-linux-android[0-9]+)")
scfa_never("--?target[= ][^ \"]+|-arch (x86_64h|arm64e)" "the name of a target chooses a processor by the back door"
  LIKE --target=x86_64h-apple-macos14 --target=arm64ec-pc-windows-msvc --target=armv9-none-linux-android28 "-target x86_64h-apple-macos14" "-arch arm64e")
scfa_never("-fstrict-vtable-pointers" "the compiler may go on with the class that an object's memory had before"
  LIKE -fstrict-vtable-pointers)
scfa_never("-mllvm(=[^ \";]*)?" "an inner switch of the compiler is for its authors: one that no row of cmake/settings names was never measured"
  LIKE -mllvm -mllvm=-inline-threshold=9)
scfa_never("@[^ \";]+|--config(-[a-z]+-dir)?([ =][^ \";]+)?" "the options in that file are not in the command, where this check reads them"
  LIKE @more.rsp --config=more.cfg "--config more.cfg")
scfa_never("-fbuiltin" "the compiler may answer a call of the C library itself, with other bits" LIKE -fbuiltin)
scfa_never("-fsplit-lto-unit" "files that only register something start before all others, in another order than on other systems"
  LIKE -fsplit-lto-unit)
scfa_never("-mno-outline-atomics" "each atomic operation is slow on all newer phones" LIKE -mno-outline-atomics)
scfa_never("-Wl,-z,max-page-size=(4096|0x1000)" "phones with memory pages of 16 KB do not start the game"
  LIKE -Wl,-z,max-page-size=4096)
scfa_never("-O[01sz]|-O2|/O[d1]" "the compiler does less than it can for the speed of the game" WHEN OPTIMIZED
  LIKE -O0 -O2 -Os /Od)

# The compiler gets new options for floating point and for processors with each release, and one that nobody listed above
# would pass. So each argument that begins like this has to stand in a row of cmake/settings that holds for the build.
# CMake itself gives each command the oldest macOS, by the toolchain file.
scfa_only_by_a_row(
  "-f(no-)?(fp-|excess-precision|float-|cx-|complex-arithmetic|approx-func|honor-|denormal-|signed-zeros|veclib|[a-z-]*math)"
  "it can change a result of the simulation" LIKE -ffp-eval-method=double -ffp-invented=1 -fexcess-precision=fast
  -frounding-math -fveclib=SLEEF)
scfa_only_by_a_row("-m[a-z0-9]|-target-(cpu|feature)|[-/](arch|fp):"
  "it chooses the processor, or how it computes" LIKE -mfpmath=387 -mlong-double-64 -msse4.2 -minvented -fp:fast /arch:AVX9
  UNLESS "-mmacosx-version-min=|-mllvm")
# What follows -Xclang goes past the options that people have. CMake itself writes these three, for precompiled headers.
scfa_only_by_a_row("-Xclang[ =][-@]" "an inner option of the compiler can change a result, and nobody measured it"
  LIKE "-Xclang -menable-no-nans" "-Xclang -fno-invented" "-Xclang=-disable-llvm-passes"
  UNLESS "-Xclang -(include|include-pch|emit-pch)$")
# With ThinLTO the linker makes the machine code, so its words count like the compiler's. They reach it in one argument
# behind commas (-Wl,), as an argument of their own (-Xlinker), with an equals sign or a colon (lld-link), or in a file.
scfa_only_by_a_row("-Wl,([^ \";]*,)?(--?(mllvm|mcpu|mattr|plugin-opt|lto-)|@)|--?(plugin-opt|lto-|mattr)|[-/][mM][lL][lL][vV][mM][:=]"
  "the linker makes the code of a ThinLTO build, and this can change a result"
  LIKE -Wl,-mllvm,-fp-contract=fast -Wl,--gc-sections,-mllvm,-fp-contract=fast -Wl,-mllvm=-fp-contract=fast -Wl,-mcpu,apple-m4
  -Wl,-mcpu=apple-m4 -Wl,-mattr=+fma -Wl,--plugin-opt=-fp-contract=fast -Wl,-plugin-opt,mcpu=x86-64-v3 -Wl,--lto-O1 -Wl,@more.rsp
  "-Xlinker -mllvm -Xlinker -fp-contract=fast" "-Xlinker --plugin-opt=-fp-contract=fast" "-Xlinker -mcpu=apple-m4"
  "-Xlinker @more.rsp" /mllvm:-fp-contract=fast -mllvm:-fp-contract=fast /MLLVM:-fp-contract=fast /mllvm=-fp-contract=fast)
