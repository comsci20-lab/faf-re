// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "legacy/containers/Vector.h"
#include "moho/resource/CSimResources.h"
#include "moho/resource/ResourceDeposit.h"
#include "moho/resource/ResourceReflectionHelpers.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] const scfa::RRef& NullOwnerRef() noexcept
  {
    static const scfa::RRef kNullOwner{nullptr, nullptr};
    return kNullOwner;
  }

} // namespace

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<CSimResources>::Deserialize`.
   */
  void CSimResources::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    scfa::RType* const vectorType = scfa::RTypeOf<fa::vector<moho::ResourceDeposit>>();
    SCFA_ASSERT(vectorType != nullptr);
    archive->Read(vectorType, &deposits_, NullOwnerRef());
    RES_NoteDepositsChanged(); // Added in our engine implementation (sim_DepositIndex)
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<CSimResources>::Serialize`.
   */
  void CSimResources::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    scfa::RType* const vectorType = scfa::RTypeOf<fa::vector<moho::ResourceDeposit>>();
    SCFA_ASSERT(vectorType != nullptr);
    archive->Write(vectorType, &deposits_, NullOwnerRef());
  }
} // namespace moho

namespace moho
{
  struct CSimResourcesSerializer : scfa::SerSaveLoadHelper<CSimResources>
  {};
} // namespace moho

namespace
{
  moho::CSimResourcesSerializer gCSimResourcesSerializer;
} // namespace
