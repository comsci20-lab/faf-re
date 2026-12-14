// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "gpg/core/algorithms/Cluster.h"

namespace moho
{
  // Compatibility shim: path-layer names map directly to recovered HaStar types.
  using Cluster = gpg::HaStar::Cluster;
  using SubCluster = gpg::HaStar::Subcluster;
  using ClusterMap = gpg::HaStar::ClusterMap;
} // namespace moho
