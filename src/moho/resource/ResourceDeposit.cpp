// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ResourceDeposit.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "moho/collision/CGeomSolid3.h"
#include "moho/resource/EResourceTypeTypeInfo.h"
#include "moho/sim/STIMap.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  constexpr float kTerrainHeightWordScale = 1.0f / 128.0f;

  [[nodiscard]] int ClampTerrainSampleIndex(
    const int value,
    const int maxInclusive
  ) noexcept
  {
    // Preserve binary clamp order: upper clamp first, then clamp to zero.
    int clamped = value;
    if (clamped >= maxInclusive) {
      clamped = maxInclusive;
    }
    if (clamped < 0) {
      clamped = 0;
    }
    return clamped;
  }

  void ExtendBoundsWithTerrainCorner(
    moho::math::AxisAlignedBox3f& bounds,
    const moho::CHeightField& field,
    const int worldX,
    const int worldZ
  ) noexcept
  {
    const int sampleX = ClampTerrainSampleIndex(worldX, field.width - 1);
    const int sampleZ = ClampTerrainSampleIndex(worldZ, field.height - 1);
    const float terrainY = static_cast<float>(field.data[sampleX + sampleZ * field.width]) * kTerrainHeightWordScale;

    const float pointX = static_cast<float>(worldX);
    const float pointZ = static_cast<float>(worldZ);
    bounds.Min.x = std::min(bounds.Min.x, pointX);
    bounds.Min.y = std::min(bounds.Min.y, terrainY);
    bounds.Min.z = std::min(bounds.Min.z, pointZ);
    bounds.Max.x = std::max(bounds.Max.x, pointX);
    bounds.Max.y = std::max(bounds.Max.y, terrainY);
    bounds.Max.z = std::max(bounds.Max.z, pointZ);
  }

  [[nodiscard]] moho::ResourceDepositTypeInfo& AcquireResourceDepositTypeInfo()
  {
    static moho::ResourceDepositTypeInfo sInstance;
    return sInstance;
  }

  struct ResourceDepositTypeInfoStartup
  {
    ResourceDepositTypeInfoStartup()
    {
      moho::register_ResourceDepositTypeInfo();
    }
  };

  [[maybe_unused]] ResourceDepositTypeInfoStartup gResourceDepositTypeInfoStartup;
} // namespace

scfa::RType* moho::ResourceDeposit::sType = nullptr;

namespace moho
{
  /**
   * Loads one reflected `ResourceDeposit` payload from an archive by reading
   * the footprint rectangle first, then the resource-type lane.
   */
  void ResourceDeposit::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    const scfa::RRef ownerRef{};
    archive->Read(scfa::RTypeOf<scfa::Rect2i>(), this, ownerRef);
    archive->Read(scfa::RTypeOf<moho::EResourceType>(), &depositType, ownerRef);
  }

  /**
   * Writes one reflected `ResourceDeposit` payload into an archive by writing the footprint rectangle lane first and
   * the resource-type lane second.
   */
  void ResourceDeposit::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    const scfa::RRef footprintOwnerRef{};
    archive->Write(scfa::RTypeOf<scfa::Rect2i>(), this, footprintOwnerRef);

    const scfa::RRef depositTypeOwnerRef{};
    archive->Write(scfa::RTypeOf<moho::EResourceType>(), &depositType, depositTypeOwnerRef);
  }

  /**
   * Samples terrain heights at the deposit rectangle corners, builds a world-space
   * AABB, and tests it against the clipping solid.
   */
  bool ResourceDeposit::Intersects(
    const CGeomSolid3& solid,
    const CHeightField& field
  ) const
  {
    moho::math::AxisAlignedBox3f bounds{
      {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()},
      {-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()}
    };

    ExtendBoundsWithTerrainCorner(bounds, field, footprintRect.x0, footprintRect.z0);
    ExtendBoundsWithTerrainCorner(bounds, field, footprintRect.x0, footprintRect.z1);
    ExtendBoundsWithTerrainCorner(bounds, field, footprintRect.x1, footprintRect.z0);
    ExtendBoundsWithTerrainCorner(bounds, field, footprintRect.x1, footprintRect.z1);
    return solid.Intersects(bounds);
  }

  ResourceDepositTypeInfo::ResourceDepositTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(ResourceDeposit), this);
  }

  ResourceDepositTypeInfo::~ResourceDepositTypeInfo() = default;

  const char* ResourceDepositTypeInfo::GetName() const
  {
    return "ResourceDeposit";
  }

  void ResourceDepositTypeInfo::Init()
  {
    size_ = sizeof(ResourceDeposit);
    scfa::RType::Init();
    Finish();
  }

  void register_ResourceDepositTypeInfo()
  {
    (void)AcquireResourceDepositTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ResourceDepositTypeInfo_91baf4,
  moho::register_ResourceDepositTypeInfo
)

namespace moho
{
  struct ResourceDepositSerializer : scfa::SerSaveLoadHelper<ResourceDeposit>
  {};
} // namespace moho

namespace
{
  moho::ResourceDepositSerializer gResourceDepositSerializer;
} // namespace
