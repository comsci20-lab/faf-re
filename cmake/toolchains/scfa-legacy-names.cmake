# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Toolchain settings were named FAF_<name> before 2026-12-08 and are SCFA_<name> now. A value given under
# the old name (-DFAF_LLVM_ROOT=... on the command line, or an older build folder's cache) is used when the
# new name has none. Included first by every toolchain file; try_compile projects read it again, so it only
# copies and never removes. The project's own settings go through cmake/ScfaLegacyNames.cmake.
foreach(_scfa_name
    LLVM_ROOT MSVC_TOOLS_DIR WINSDK_DIR WINSDK_VERSION
    LINUX_LLVM_ROOT LINUX_ALLOW_UNPINNED_TOOLCHAIN
    MACOS_ALLOW_UNPINNED_TOOLCHAIN
    ANDROID_NDK ANDROID_ALLOW_UNPINNED_NDK)
  if(NOT DEFINED SCFA_${_scfa_name} AND DEFINED FAF_${_scfa_name})
    set(SCFA_${_scfa_name} "${FAF_${_scfa_name}}")
  endif()
endforeach()
unset(_scfa_name)
