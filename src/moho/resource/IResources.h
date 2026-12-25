// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <type_traits>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/Rect2.h"
#include "scfa/core/utils/NonCopyable.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/math/GridPos.h"
#include "ResourceDeposit.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class CGeomSolid3;
  class CHeightField;

  class IResources : public scfa::NonCopyable
  {
  public:
    static scfa::RType* sType;

  protected:
    /**
     * Initializes this interface subobject's base vtable pointer.
     */
    IResources() noexcept;

  public:
    /**
     * Restores the base vtable lane for this interface during teardown.
     */
    virtual ~IResources() noexcept;

    virtual void AddDeposit(EDepositType type, scfa::Rect2i* pos) = 0;
    virtual void AddDepositPoint(EDepositType type, moho::math::Vector3f* pos, moho::math::Vector2i* size) = 0;
    virtual const fa::vector<ResourceDeposit>& GetDeposits() const = 0;
    virtual fa::vector<ResourceDeposit>& GetDeposits() = 0;
    virtual bool IsDepositAt(scfa::Rect2i* pos, EDepositType type) = 0;
    virtual bool IsDepositAtPoint(moho::math::Vector3f* pos, moho::math::Vector2i* size, EDepositType type) = 0;
    virtual void DepositCollides(
      CGeomSolid3* solid,
      CHeightField* field,
      scfa::fastvector<ResourceDeposit>* outDeposits,
      EDepositType type
    ) = 0;
    virtual bool DepositIsInArea(EDepositType type, scfa::Rect2i* area) = 0;
    virtual bool DepositIsInAreaPoint(EDepositType type, moho::math::Vector3f* pos, moho::math::Vector2i* size) = 0;
    virtual bool FindClosestDeposit(GridPos* from, GridPos* outPos, float radius, EDepositType type) = 0;
    virtual bool AreaHasDeposit(EDepositType type, scfa::Rect2f* area) = 0;

    /**
     * Maps one deposit-type string to its `EDepositType` enum lane (`""`,
     * `"Mass"`, `"Hydrocarbon"`), returning `kNone` when unmatched.
     */
    [[nodiscard]] static EDepositType Translate(const fa::string& depositTypeName);

    /**
     * Returns one deposit-type string table entry by enum index.
     */
    [[nodiscard]] static const fa::string* Translate(EDepositType depositType);
  };

  /**
   * Scans one contiguous string array range for an exact match and returns the
   * first matching element or `end` when no match is found.
   */
  fa::string* SearchStringArrayFor(fa::string* begin, fa::string* end, const fa::string* value);

  static_assert(std::is_polymorphic<IResources>::value, "IResources must remain polymorphic");
  static_assert(std::is_abstract<IResources>::value, "IResources must remain abstract");
} // namespace moho
