// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/collision/CColPrimitiveBox3f.h"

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
  moho::Box3fTypeInfo gBox3fTypeInfo;

  struct Box3fTypeInfoBootstrap
  {
    Box3fTypeInfoBootstrap()
    {
      moho::register_Box3fTypeInfo();
    }
  };

  Box3fTypeInfoBootstrap gBox3fTypeInfoBootstrap;

} // namespace

namespace moho::math
{
  template <>
  void Box3<float>::MemberDeserialize(
    scfa::ReadArchive* archive
  )
  {
    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3<float>>();

    scfa::RRef ownerRef{};
    archive->Read(vector3Type, &Center, ownerRef);

    scfa::RRef axis0OwnerRef{};
    archive->Read(vector3Type, &Axis[0], axis0OwnerRef);

    scfa::RRef axis1OwnerRef{};
    archive->Read(vector3Type, &Axis[1], axis1OwnerRef);

    scfa::RRef axis2OwnerRef{};
    archive->Read(vector3Type, &Axis[2], axis2OwnerRef);

    archive->ReadFloat(&Extent[0]);
    archive->ReadFloat(&Extent[1]);
    archive->ReadFloat(&Extent[2]);
  }

  template <>
  void Box3<float>::MemberSerialize(
    scfa::WriteArchive* archive
  ) const
  {
    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3<float>>();

    scfa::RRef ownerRef{};
    archive->Write(vector3Type, &Center, ownerRef);

    scfa::RRef axis0OwnerRef{};
    archive->Write(vector3Type, &Axis[0], axis0OwnerRef);

    scfa::RRef axis1OwnerRef{};
    archive->Write(vector3Type, &Axis[1], axis1OwnerRef);

    scfa::RRef axis2OwnerRef{};
    archive->Write(vector3Type, &Axis[2], axis2OwnerRef);

    archive->WriteFloat(Extent[0]);
    archive->WriteFloat(Extent[1]);
    archive->WriteFloat(Extent[2]);
  }
} // namespace moho::math

namespace moho
{
  Box3fTypeInfo::Box3fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Box3<float>), this);
  }

  Box3fTypeInfo::~Box3fTypeInfo() = default;

  const char* Box3fTypeInfo::GetName() const
  {
    return "Box3f";
  }

  void Box3fTypeInfo::Init()
  {
    size_ = sizeof(moho::math::Box3f);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Touches startup-owned Box3f typeinfo storage so process-lifetime static
   * teardown is retained by CRT registration.
   */
  void register_Box3fTypeInfo()
  {
    (void)gBox3fTypeInfo;
  }

  template <>
  const moho::math::Box3f& Invalid<moho::math::Box3f>()
  {
    static bool initialized = false;
    static moho::math::Box3f invalid{};

    if (!initialized) {
      const float nanValue = scfa::NaN;
      const moho::math::Vector3<float> invalidVector{nanValue, nanValue, nanValue};
      invalid =
        moho::math::Box3f(invalidVector, invalidVector, invalidVector, invalidVector, nanValue, nanValue, nanValue);
      initialized = true;
    }

    return invalid;
  }
} // namespace moho

namespace
{
  [[nodiscard]] scfa::RRef MakeDColPrimBoxRef(
    moho::CColPrimitive<moho::math::Box3f>* object
  )
  {
    scfa::RRef ref{};
    ref.mObj = object;
    ref.mType = scfa::RTypeOf<moho::CColPrimitive<moho::math::Box3f>>();
    return ref;
  }

} // namespace

namespace moho
{
  DColPrimBoxTypeInfo::DColPrimBoxTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CColPrimitive<moho::math::Box3f>), this);
  }

  DColPrimBoxTypeInfo::~DColPrimBoxTypeInfo() = default;

  const char* DColPrimBoxTypeInfo::GetName() const
  {
    return "DColPrimBox";
  }

  /**
   * Registers `CColPrimitiveBase` as this type's reflected base at offset 0 -
   * the primitive derives from it singly.
   */
  void DColPrimBoxTypeInfo::AddBase_CColPrimitiveBase(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(!typeInfo->initFinished_);

    scfa::AddReflectedBaseType(typeInfo, scfa::RTypeOf<moho::CColPrimitiveBase>());
  }

  void DColPrimBoxTypeInfo::Init()
  {
    size_ = sizeof(CColPrimitive<moho::math::Box3f>);
    scfa::RType::Init();
    AddBase_CColPrimitiveBase(this);
    Finish();
  }

  /**
   * Installs the startup-owned `DColPrimBoxTypeInfo` instance.
   */
  void register_DColPrimBoxTypeInfo()
  {
    static DColPrimBoxTypeInfo sInstance;
    (void)sInstance;
  }
} // namespace moho

namespace
{
  struct DColPrimBoxTypeInfoBootstrap
  {
    DColPrimBoxTypeInfoBootstrap()
    {
      (void)moho::register_DColPrimBoxTypeInfo();
    }
  };

  [[maybe_unused]] DColPrimBoxTypeInfoBootstrap gDColPrimBoxTypeInfoBootstrap;

} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_Box3fTypeInfo_88284f,
  moho::register_Box3fTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_DColPrimBoxTypeInfo_88284f,
  moho::register_DColPrimBoxTypeInfo
)

namespace moho
{
  void CColPrimitive<moho::math::Box3f>::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    moho::math::Box3f shape{};
    moho::math::Vector3f localCenter{};
    const scfa::RRef ownerRef{};

    archive.Read(scfa::RTypeOf<moho::math::Box3f>(), &shape, ownerRef);
    archive.Read(scfa::RTypeOf<moho::math::Vector3f>(), &localCenter, ownerRef);

    auto* object = new CColPrimitive<moho::math::Box3f>(shape);
    if (object != nullptr) {
      object->mLocalCenter = localCenter;
    }

    result.SetUnowned(MakeDColPrimBoxRef(object), 0u);
  }

  void CColPrimitive<moho::math::Box3f>::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    moho::math::Vector3f center{};
    scfa::RRef shapeOwnerRef{};
    archive.Write(scfa::RTypeOf<moho::math::Box3f>(), GetBox(), shapeOwnerRef);

    scfa::RRef centerOwnerRef{};
    archive.Write(scfa::RTypeOf<moho::math::Vector3f>(), GetCenter(&center), centerOwnerRef);
    result.SetUnowned(0u);
  }

  /**
   * `scfa::SerSaveConstructHelper<CColPrimitive<moho::math::Box3f>>`.
   */
  struct DColPrimBoxSaveConstruct : scfa::SerSaveConstructHelper<CColPrimitive<moho::math::Box3f>>
  {};

  /**
   * `scfa::SerConstructHelper<CColPrimitive<moho::math::Box3f>>`.
   */
  struct DColPrimBoxConstruct : scfa::SerConstructHelper<CColPrimitive<moho::math::Box3f>>
  {};
} // namespace moho

namespace
{
  moho::DColPrimBoxSaveConstruct gDColPrimBoxSaveConstruct;

  moho::DColPrimBoxConstruct gDColPrimBoxConstruct;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Box3f>`.
   */
  struct Box3fSerializer : scfa::SerSaveLoadHelper<moho::math::Box3f>
  {};
} // namespace moho

namespace
{
  moho::Box3fSerializer gBox3fSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Box3f>>`.
   */
  struct DColPrimBoxSerializer : scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Box3f>>
  {};
} // namespace moho

namespace
{
  moho::DColPrimBoxSerializer gDColPrimBoxSerializer;
} // namespace
