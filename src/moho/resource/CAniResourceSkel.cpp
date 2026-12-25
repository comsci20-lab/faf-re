// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CAniResourceSkel.h"

#include "moho/resource/SScmFile.h"
#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/resource/RScmResource.h"
#include "moho/misc/FileWaitHandleSet.h"

namespace moho
{
  scfa::RType* CAniResourceSkel::sType = nullptr;

  /**
   * Delegates to the `CAniSkel` base ctor to parse the SCM skeleton, then installs the derived vtable (implicit) and
   * copies the resource name into `mName`.
   */
  CAniResourceSkel::CAniResourceSkel(
    const fa::string& name,
    const std::shared_ptr<const SScmFile>& file
  )
    : CAniSkel(file)
  {
    mName.assign(name, 0, fa::string::npos);
  }

  CAniResourceSkel::~CAniResourceSkel()
  {
    mName.tidy(true, 0u);
  }
} // namespace moho

namespace moho
{
  void CAniResourceSkel::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    fa::string path;
    archive.ReadString(&path);
    std::shared_ptr<const CAniSkel> skeleton;
    if (const std::shared_ptr<RScmResource> model = GetModel(path.c_str(), nullptr)) {
      skeleton = model->GetSkeleton();
    }
    result.SetShared(skeleton, 1u);
  }

  void CAniResourceSkel::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    fa::string mountedPath;
    (void)FILE_ToMountedPath(&mountedPath, mName.c_str());
    archive.WriteString(&mountedPath);
    result.SetShared(1u);
  }

  struct CAniResourceSkelSaveConstruct : scfa::SerSaveConstructHelper<CAniResourceSkel>
  {};

  struct CAniResourceSkelConstruct : scfa::SerConstructHelper<CAniResourceSkel>
  {};
} // namespace moho

namespace
{
  moho::CAniResourceSkelSaveConstruct gCAniResourceSkelSaveConstruct;

  moho::CAniResourceSkelConstruct gCAniResourceSkelConstruct;
} // namespace
