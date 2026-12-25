// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SimArmy.h"

#include <cstddef>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/SSTIArmyConstantData.h"

namespace moho
{
  scfa::RType* IArmy::sType = nullptr;
  scfa::RType* SimArmy::sType = nullptr;
  scfa::RType* SimArmy::sPointerType = nullptr;

  scfa::RType* IArmy::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(IArmy));
    }
    return sType;
  }

  /**
   * Constructs the two replicated payload members, constant data then
   * variable data.
   */
  IArmy::IArmy()
    : mConstDat()
    , mVarDat()
  {}

  scfa::RType* SimArmy::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(SimArmy));
    }
    return sType;
  }

  /**
   * Constructs the `IArmy` base subobject and installs the
   * `SimArmy` vtable on the complete object.
   */
  SimArmy::SimArmy() = default;

  /**
   * Lazily resolves and caches the reflected pointer type for `SimArmy*` by driving the startup registrar
   * `preregister_SimArmyPointerTypeStartup`.
   */
  scfa::RType* SimArmy::GetPointerType()
  {
    (void)StaticGetClass();

    scfa::RType* cached = sPointerType;
    if (!cached) {
      cached = scfa::preregister_SimArmyPointerTypeStartup();
      if (!cached) {
        cached = scfa::LookupRType(typeid(SimArmy*));
      }
      sPointerType = cached;
    }

    return cached;
  }

  void SimArmy::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    IArmy* const base = static_cast<IArmy*>(this);
    scfa::RType* type = IArmy::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(IArmy));
      IArmy::sType = type;
    }

    scfa::RRef owner{};
    archive->Read(type, base, owner);
  }

  void SimArmy::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    const IArmy* const base = static_cast<const IArmy*>(this);
    scfa::RType* type = IArmy::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(IArmy));
      IArmy::sType = type;
    }

    scfa::RRef owner{};
    archive->Write(type, base, owner);
  }

  IArmy::~IArmy() = default;

  SimArmy::~SimArmy() = default;
} // namespace moho

namespace moho
{
  struct SimArmySerializer : scfa::SerSaveLoadHelper<SimArmy>
  {};
} // namespace moho

namespace
{
  moho::SimArmySerializer gSimArmySerializer;
} // namespace
