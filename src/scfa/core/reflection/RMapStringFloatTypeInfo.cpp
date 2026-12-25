// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/RMapStringFloatTypeInfo.h"

#include <map>
#include <string>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "legacy/containers/Map.h"

namespace
{
  using TypeInfo = scfa::RMapStringFloatTypeInfo;

  [[nodiscard]] TypeInfo& AcquireMapStringFloatTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct MapStringFloatTypeInfoBootstrap
  {
    MapStringFloatTypeInfoBootstrap()
    {
      (void)scfa::register_MapStringFloat_Type();
    }
  };

  [[maybe_unused]] MapStringFloatTypeInfoBootstrap gMapStringFloatTypeInfoBootstrap;
} // namespace

namespace scfa
{
  /**
   * Builds the lexical map type label `"map<key,value>"` once from the
   * runtime key/value RTTI names and returns it.
   */
  const char* RMapStringFloatTypeInfo::GetName() const
  {
    // The key descriptor is registered under the engine ABI string type by
    // RStringType.cpp; typeid(std::string) is a different type here.
    static const fa::string sName = scfa::STR_Printf(
      "map<%s,%s>", scfa::LookupRType(typeid(fa::string))->GetName(), scfa::LookupRType(typeid(float))->GetName()
    );
    return sName.c_str();
  }

  /**
   * Formats inherited lexical text and appends current map element count.
   */
  fa::string RMapStringFloatTypeInfo::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    const auto* const map = static_cast<const fa::map<fa::string, float>*>(ref.mObj);
    const int size = map ? static_cast<int>(map->size()) : 0;
    return scfa::STR_Printf("%s, size=%d", base.c_str(), size);
  }

  /**
   * Clears destination storage, then reads `count` serialized
   * `string -> float` pairs from the archive.
   */
  void RMapStringFloatTypeInfo::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    if (archive == nullptr || objectPtr == 0) {
      return;
    }

    auto* const destination = static_cast<fa::map<fa::string, float>*>(objectPtr);
    unsigned int count = 0u;
    archive->ReadCount(&count);

    destination->clear();
    for (unsigned int index = 0u; index < count; ++index) {
      fa::string key{};
      float value = 0.0f;
      archive->ReadString(&key);
      archive->ReadFloat(&value);
      (*destination)[key] = value;
    }
  }

  /**
   * Writes map size followed by each key/value pair in map-order.
   */
  void RMapStringFloatTypeInfo::SerSave(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef*
  )
  {
    if (archive == nullptr) {
      return;
    }

    const auto* const source = static_cast<const fa::map<fa::string, float>*>(objectPtr);
    const unsigned int count = source != nullptr ? static_cast<unsigned int>(source->size()) : 0u;
    archive->WriteUInt(count);

    if (source == nullptr) {
      return;
    }

    for (const auto& entry : *source) {
      fa::string key(entry.first);
      archive->WriteString(&key);
      archive->WriteFloat(entry.second);
    }
  }

  /**
   * Sets map size/version metadata and binds map serializer callbacks.
   */
  void RMapStringFloatTypeInfo::Init()
  {
    size_ = sizeof(fa::map<fa::string, float>);
    version_ = 1;
    serLoadFunc_ = &RMapStringFloatTypeInfo::SerLoad;
    serSaveFunc_ = &RMapStringFloatTypeInfo::SerSave;
  }

  scfa::RType* register_MapStringFloat_Type_00()
  {
    TypeInfo& typeInfo = AcquireMapStringFloatTypeInfo();
    scfa::PreRegisterRType(typeid(std::map<std::string, float>), &typeInfo);
    return &typeInfo;
  }

  void register_MapStringFloat_Type()
  {
    (void)register_MapStringFloat_Type_00();
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_MapStringFloat_Type_00_7b60b7,
  scfa::register_MapStringFloat_Type_00
)
