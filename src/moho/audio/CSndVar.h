// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
} // namespace scfa

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  /**
   * Resolvable sound variable descriptor: the resolved runtime variable id
   * (0xFFFF = unresolved/invalid), the resolve-attempt flag (set by DoResolve)
   * and the variable name.
   */
  class CSndVar
  {
  public:
    /**
     * Reads the variable name and hands back the shared variable of that name, owned
     * by the sound system. Inlined into `SerConstructHelper<CSndVar>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the variable's name. Inlined into
     * `SerSaveConstructHelper<CSndVar>::SaveConstructArgs`.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    inline static scfa::RType* sType = nullptr;

    /**
     * Initializes variable id/flags and stores the variable name token.
     */
    explicit CSndVar(const char* name);

    /**
     * Releases name storage and resets the instance to unresolved state.
     */
    ~CSndVar();

    /**
     * Lazily resolves the named global sound variable id and caches the result.
     */
    bool DoResolve() const;

  public:
    mutable std::uint16_t mState;
    mutable std::uint8_t mResolved;
    fa::string mName;
  };

  /**
   * Returns one interned `CSndVar` for the supplied variable name, creating a
   * new descriptor on first use.
   */
  CSndVar* SND_FindOrCreateVariable(const fa::string& variableName);
} // namespace moho
