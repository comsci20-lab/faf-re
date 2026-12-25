// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/animation/CAniSkel.h"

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
  class CAniDefaultSkel : public CAniSkel
  {
  public:
    /**
     * Hands back the one default skeleton, shared. Inlined into
     * `SerConstructHelper<CAniDefaultSkel>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves nothing but the ownership (owned). Inlined into
     * `SerSaveConstructHelper<CAniDefaultSkel>::SaveConstructArgs`.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    static scfa::RType* sType;

    /**
     * Initializes the process-default skeleton with one `Root` bone and one
     * matching bone-name index entry, then rebuilds bounds.
     */
    CAniDefaultSkel();

    ~CAniDefaultSkel() override;
  };
} // namespace moho
