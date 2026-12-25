// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/CSndVar.h"

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <vector>

#include "scfa/core/algorithms/MD5.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "scfa/core/utils/Logging.h"
#include "legacy/containers/Map.h"
#include "legacy/containers/Vector.h"

namespace
{
  constexpr std::uint32_t kSndVarHashSalt = 0x7BEF2693u;

  /**
   * The whole run shares one constructor group and one destructor group, and
   * CSndParams.cpp carries the full account of that run and of the node
   * layouts.
   */

  std::recursive_mutex gSndVarRegistryMutex;

  /**
   * A list of `CSndVar*`, self-linked by the constructor group. Reached by
   * `RegisterSndVarInstance`, `UnregisterSndVarInstance` and
   * `LookupSndVarNameById`.
   */
  fa::list<moho::CSndVar*> gSndVarRegistry;

  /**
   * `allocator<_Node>::allocate`, initialised by the constructor
   * group. `SND_FindOrCreateVariable` is its only reader, and reaches it by the
   * container's base address rather than by `_Myhead`.
   *
   * A multimap, and the shipped insert is the proof: it descends
   * `key < node->key ? left: right` and links, then returns `{node, true}` --
   * that is `_Tree::insert`'s `if (_Multi)` branch, which never probes for an
   * equivalent key. Key, the variable pointer.
   */
  fa::multimap<std::uint32_t, moho::CSndVar*> gSndVarNameCache;

  [[nodiscard]] std::uint32_t HashSndVarName(
    const fa::string& name
  )
  {
    const std::string hashInput(name.c_str(), name.size());
    return scfa::Hash(hashInput, kSndVarHashSalt);
  }

  [[nodiscard]] moho::CSndVar* FindCachedSndVarByNameLocked(
    const fa::string& variableName,
    const std::uint32_t nameHash
  )
  {
    const auto [first, last] = gSndVarNameCache.equal_range(nameHash);
    for (auto it = first; it != last; ++it) {
      moho::CSndVar* const entry = it->second;
      if (entry != nullptr && entry->mName.view() == variableName.view()) {
        return entry;
      }
    }

    return nullptr;
  }

  void RemoveCachedSndVarByPointerLocked(
    const moho::CSndVar* const value
  )
  {
    for (auto it = gSndVarNameCache.begin(); it != gSndVarNameCache.end();) {
      if (it->second == value) {
        it = gSndVarNameCache.erase(it);
      } else {
        ++it;
      }
    }
  }

  /**
   * Registers one `CSndVar` instance in the process-global variable-name lane. `push_back` on the `fa::list<CSndVar*>`
   * registry instantiates the generic `list<T>::insert` node-buy/`_Incsize` pair.
   */
  void RegisterSndVarInstance(
    moho::CSndVar* const value
  )
  {
    std::lock_guard<std::recursive_mutex> lock(gSndVarRegistryMutex);
    gSndVarRegistry.push_back(value);
  }

  /**
   * Removes one `CSndVar` instance from the process-global variable-name lane.
   */
  void UnregisterSndVarInstance(
    const moho::CSndVar* const value
  )
  {
    std::lock_guard<std::recursive_mutex> lock(gSndVarRegistryMutex);
    RemoveCachedSndVarByPointerLocked(value);
    for (auto it = gSndVarRegistry.begin(); it != gSndVarRegistry.end();) {
      if (*it == value) {
        it = gSndVarRegistry.erase(it);
      } else {
        ++it;
      }
    }
  }

  /**
   * Returns the registered variable name for one resolved variable id, or an
   * empty string when no matching descriptor is present.
   */
  fa::string LookupSndVarNameById(
    const std::uint16_t variableId
  )
  {
    std::lock_guard<std::recursive_mutex> lock(gSndVarRegistryMutex);
    for (const moho::CSndVar* const entry : gSndVarRegistry) {
      if (entry != nullptr && entry->mState == variableId) {
        return entry->mName;
      }
    }

    return fa::string("");
  }

} // namespace

namespace moho
{
  /**
   * Returns one interned `CSndVar` for the supplied variable name.
   */
  CSndVar* SND_FindOrCreateVariable(
    const fa::string& variableName
  )
  {
    if (variableName.empty()) {
      return nullptr;
    }

    std::lock_guard<std::recursive_mutex> lock(gSndVarRegistryMutex);

    const std::uint32_t nameHash = HashSndVarName(variableName);
    if (CSndVar* const cached = FindCachedSndVarByNameLocked(variableName, nameHash); cached != nullptr) {
      return cached;
    }

    CSndVar* const created = new CSndVar(variableName.c_str());
    (void)gSndVarNameCache.insert({nameHash, created});
    return created;
  }

  /**
   * Initializes one unresolved sound-variable descriptor and registers it in
   * the global variable-name lane.
   */
  CSndVar::CSndVar(
    const char* const name
  )
    : mState(0xFFFFu)
    , mResolved(0u)
    , mName()
  {
    mName.assign_owned(name);
    RegisterSndVarInstance(this);
  }

  /**
   * Unregisters one descriptor and tears down owned name storage.
   */
  CSndVar::~CSndVar()
  {
    UnregisterSndVarInstance(this);
    mName.tidy(true, 0u);
    mState = 0xFFFFu;
    mResolved = 0u;
  }

  /**
   * int variableId
   *
   * Returns the registered name for one global sound variable id.
   */
  fa::string SND_GetVariableName(
    const int variableId
  )
  {
    return LookupSndVarNameById(static_cast<std::uint16_t>(variableId));
  }
} // namespace moho

namespace moho
{
  void CSndVar::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    fa::string name;
    archive.ReadString(&name);
    result.SetOwned(scfa::MakeRRef(SND_FindOrCreateVariable(name)), 1u);
  }

  void CSndVar::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WriteString(&mName);
    result.SetOwned(1u);
  }

  struct CSndVarSaveConstruct : scfa::SerSaveConstructHelper<CSndVar>
  {};

  struct CSndVarConstruct : scfa::SerConstructHelper<CSndVar>
  {};
} // namespace moho

namespace
{
  moho::CSndVarSaveConstruct gCSndVarSaveConstruct;

  moho::CSndVarConstruct gCSndVarConstruct;
} // namespace
