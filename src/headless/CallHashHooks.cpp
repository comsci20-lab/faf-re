// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The hooks -finstrument-functions calls in a SCFA_CALL_HASH_BUILD (CMakeLists.txt). They do
// nothing: the flag is there because its entry call takes each function's address, which keeps
// each internal function's calling convention and parameters as its PDB signature says.
extern "C" __attribute__((no_instrument_function)) void __cyg_profile_func_enter(
  void*,
  void*
)
{}
extern "C" __attribute__((no_instrument_function)) void __cyg_profile_func_exit(
  void*,
  void*
)
{}
