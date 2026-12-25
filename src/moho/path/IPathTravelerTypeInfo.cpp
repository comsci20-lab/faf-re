// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/path/IPathTravelerTypeInfo.h"

#include <cstdlib>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/DList.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/path/IPathTraveler.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  class RDListType_IPathTraveler : public RType
  {
  public:
    ~RDListType_IPathTraveler() override;

    /**
     * Returns the cached lexical label for the reflected
     * `DList<IPathTraveler,void>` lane.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Returns inherited lexical text for the reflected DList lane.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    /**
     * Initializes reflected size/version lanes and serializer callbacks for
     * one `DList<IPathTraveler,void>` payload.
     */
    void Init() override;

    /**
     * Reads unowned `IPathTraveler` pointers until null and links each
     * traveler node into the destination intrusive list.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes each intrusive-list traveler as an unowned raw-pointer lane,
     * then emits a trailing null traveler sentinel.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };
} // namespace scfa

namespace
{
  using PathTravelerList = scfa::DList<moho::IPathTraveler>;

} // namespace

scfa::RDListType_IPathTraveler::~RDListType_IPathTraveler() = default;

/**
 * Builds `DList<IPathTraveler,void>` once and returns it.
 */
const char* scfa::RDListType_IPathTraveler::GetName() const
{
  static const fa::string sName =
    scfa::STR_Printf("DList<%s,%s>", scfa::RTypeOf<moho::IPathTraveler>()->GetName(), scfa::RTypeOf<void>()->GetName());
  return sName.c_str();
}

/**
 * Returns inherited lexical text for the reflected DList lane.
 */
fa::string scfa::RDListType_IPathTraveler::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s", base.c_str());
}

/**
 * Initializes reflected size/version lanes and serializer callbacks for one
 * `DList<IPathTraveler,void>` payload.
 */
void scfa::RDListType_IPathTraveler::Init()
{
  size_ = sizeof(PathTravelerList);
  version_ = 1;
  serLoadFunc_ = &RDListType_IPathTraveler::SerLoad;
  serSaveFunc_ = &RDListType_IPathTraveler::SerSave;
}

/**
 * Reads unowned `IPathTraveler` pointers until null and links each traveler
 * node into the destination intrusive list.
 */
void scfa::RDListType_IPathTraveler::SerLoad(
  scfa::ReadArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const ownerRef
)
{
  auto* const listHead = static_cast<PathTravelerList*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(listHead != nullptr);
  if (!archive || !listHead) {
    return;
  }

  // Unlink, then link before the head -- a push_back, so the list comes back in
  // the order it was saved. The tree linked after the head, reversing it.
  moho::IPathTraveler* traveler = nullptr;
  archive->ReadPointer(&traveler, ownerRef);
  while (traveler != nullptr) {
    listHead->push_back(traveler);

    traveler = nullptr;
    archive->ReadPointer(&traveler, ownerRef);
  }
}

/**
 * Walks one intrusive `DList<IPathTraveler,void>` lane from head `mNext` to sentinel, writes each traveler as an
 * unowned raw pointer, then writes one trailing null pointer sentinel.
 */
void scfa::RDListType_IPathTraveler::SerSave(
  scfa::WriteArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const ownerRef
)
{
  auto* const listHead = static_cast<PathTravelerList*>(objectPtr);
  if (archive == nullptr || listHead == nullptr) {
    return;
  }

  const scfa::RRef owner = ownerRef != nullptr ? *ownerRef : scfa::RRef{};

  for (moho::IPathTraveler* const traveler : listHead->owners()) {
    archive->WritePointer<moho::IPathTraveler>(traveler, scfa::TrackedPointerState::Unowned, owner);
  }

  archive->WritePointer<moho::IPathTraveler>(nullptr, scfa::TrackedPointerState::Unowned, owner);
}

/**
 * Constructs/preregisters RTTI metadata for
 * `scfa::DList<moho::IPathTraveler,void>`.
 */
[[nodiscard]] scfa::RType* preregister_RDListType_IPathTraveler()
{
  static scfa::RDListType_IPathTraveler typeInfo;
  scfa::PreRegisterRType(typeid(scfa::DList<moho::IPathTraveler, void>), &typeInfo);
  return &typeInfo;
}

/**
 * Constructs/preregisters RTTI metadata for `moho::IPathTraveler`.
 */
[[nodiscard]] scfa::RType* preregister_IPathTravelerTypeInfo()
{
  static moho::IPathTravelerTypeInfo typeInfo;
  scfa::PreRegisterRType(typeid(moho::IPathTraveler), &typeInfo);
  return &typeInfo;
}

namespace moho
{
  IPathTravelerTypeInfo::~IPathTravelerTypeInfo() = default;

  const char* IPathTravelerTypeInfo::GetName() const
  {
    return "IPathTraveler";
  }

  void IPathTravelerTypeInfo::Init()
  {
    size_ = sizeof(IPathTraveler);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_RDListType_IPathTraveler_4b32d3,
  preregister_RDListType_IPathTraveler
)
SCFA_PREREGISTER_INIT(
  preregister_IPathTravelerTypeInfo_4b32d3,
  preregister_IPathTravelerTypeInfo
)
