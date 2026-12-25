// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/collision/CColPrimitiveSphere3f.h"

#include <cstdlib>
#include <limits>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
} // namespace

namespace moho::math
{
  template <>
  void Sphere3<float>::MemberDeserialize(
    scfa::ReadArchive* archive
  )
  {
    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3<float>>();
    scfa::RRef ownerRef{};
    archive->Read(vector3Type, &Center, ownerRef);
    archive->ReadFloat(&Radius);
  }

  template <>
  void Sphere3<float>::MemberSerialize(
    scfa::WriteArchive* archive
  ) const
  {
    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3<float>>();
    scfa::RRef ownerRef{};
    archive->Write(vector3Type, &Center, ownerRef);
    archive->WriteFloat(Radius);
  }
} // namespace moho::math

namespace moho
{
  template <>
  const moho::math::Sphere3f& Invalid<moho::math::Sphere3f>()
  {
    static bool initialized = false;
    static moho::math::Sphere3f invalid{};

    if (!initialized) {
      const float nanValue = scfa::NaN;
      invalid.Center = moho::math::Vector3<float>{nanValue, nanValue, nanValue};
      invalid.Radius = nanValue;
      initialized = true;
    }

    return invalid;
  }
} // namespace moho

namespace
{
  [[nodiscard]] scfa::RRef MakeDColPrimSphereRef(
    moho::CColPrimitive<moho::math::Sphere3f>* object
  )
  {
    scfa::RRef ref{};
    ref.mObj = object;
    ref.mType = scfa::RTypeOf<moho::CColPrimitive<moho::math::Sphere3f>>();
    return ref;
  }

} // namespace

namespace moho
{
  DColPrimSphereTypeInfo::~DColPrimSphereTypeInfo() = default;

  const char* DColPrimSphereTypeInfo::GetName() const
  {
    return "DColPrimSphere";
  }

  /**
   * Registers `CColPrimitiveBase` as this type's reflected base at offset 0 -
   * the primitive derives from it singly.
   */
  void DColPrimSphereTypeInfo::AddBase_CColPrimitiveBase(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(!typeInfo->initFinished_);

    scfa::AddReflectedBaseType(typeInfo, scfa::RTypeOf<moho::CColPrimitiveBase>());
  }

  void DColPrimSphereTypeInfo::Init()
  {
    size_ = sizeof(CColPrimitive<moho::math::Sphere3f>);
    scfa::RType::Init();
    AddBase_CColPrimitiveBase(this);
    Finish();
  }

  /**
   * Constructs/preregisters the startup-owned `DColPrimSphereTypeInfo`
   * instance for `typeid(CColPrimitive<moho::math::Sphere3f>)`.
   */
  [[nodiscard]] scfa::RType* preregister_DColPrimSphereTypeInfo()
  {
    static DColPrimSphereTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(CColPrimitive<moho::math::Sphere3f>), &sInstance);
    return &sInstance;
  }

  /**
   * Installs the startup-owned `DColPrimSphereTypeInfo` instance.
   */
  void register_DColPrimSphereTypeInfo()
  {
    (void)preregister_DColPrimSphereTypeInfo();
  }
} // namespace moho

namespace
{
  struct DColPrimSphereTypeInfoBootstrap
  {
    DColPrimSphereTypeInfoBootstrap()
    {
      (void)moho::register_DColPrimSphereTypeInfo();
    }
  };

  [[maybe_unused]] DColPrimSphereTypeInfoBootstrap gDColPrimSphereTypeInfoBootstrap;

} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_DColPrimSphereTypeInfo_2459d0,
  moho::register_DColPrimSphereTypeInfo
)
SCFA_PREREGISTER_INIT(
  preregister_DColPrimSphereTypeInfo_2459d0,
  moho::preregister_DColPrimSphereTypeInfo
)

namespace moho
{
  void CColPrimitive<moho::math::Sphere3f>::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    moho::math::Sphere3f shape{};
    moho::math::Vector3f localCenter{};
    const scfa::RRef ownerRef{};

    archive.Read(scfa::RTypeOf<moho::math::Sphere3f>(), &shape, ownerRef);
    archive.Read(scfa::RTypeOf<moho::math::Vector3f>(), &localCenter, ownerRef);

    auto* object = new CColPrimitive<moho::math::Sphere3f>(localCenter, shape.Radius);
    if (object != nullptr) {
      object->mShape.Center = shape.Center;
      object->mShape.Radius = shape.Radius;
      object->mLocalCenter = localCenter;
    }

    result.SetUnowned(MakeDColPrimSphereRef(object), 0u);
  }

  void CColPrimitive<moho::math::Sphere3f>::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    moho::math::Vector3f center{};
    scfa::RRef shapeOwnerRef{};
    archive.Write(scfa::RTypeOf<moho::math::Sphere3f>(), GetSphere(), shapeOwnerRef);

    scfa::RRef centerOwnerRef{};
    archive.Write(scfa::RTypeOf<moho::math::Vector3f>(), GetCenter(&center), centerOwnerRef);
    result.SetUnowned(0u);
  }

  /**
   * `scfa::SerSaveConstructHelper<CColPrimitive<moho::math::Sphere3f>>`.
   */
  struct DColPrimSphereSaveConstruct : scfa::SerSaveConstructHelper<CColPrimitive<moho::math::Sphere3f>>
  {};

  /**
   * `scfa::SerConstructHelper<CColPrimitive<moho::math::Sphere3f>>`.
   */
  struct DColPrimSphereConstruct : scfa::SerConstructHelper<CColPrimitive<moho::math::Sphere3f>>
  {};
} // namespace moho

namespace
{
  moho::DColPrimSphereSaveConstruct gDColPrimSphereSaveConstruct;

  moho::DColPrimSphereConstruct gDColPrimSphereConstruct;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Sphere3f>`.
   */
  struct Sphere3fSerializer : scfa::SerSaveLoadHelper<moho::math::Sphere3f>
  {};
} // namespace moho

namespace
{
  moho::Sphere3fSerializer gSphere3fSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Sphere3f>>`.
   */
  struct DColPrimSphereSerializer : scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Sphere3f>>
  {};
} // namespace moho

namespace
{
  moho::DColPrimSphereSerializer gDColPrimSphereSerializer;
} // namespace
