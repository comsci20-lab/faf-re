// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/AutoPtr.h"

namespace moho
{
  class CD3DVertexStream;
  class CD3DIndexSheet;

  /**
   * Owns the shared unit-quad vertex stream (`moho::sVertexStream`).
   */
  extern fa::auto_ptr<CD3DVertexStream> sVertexStream;

  /**
   * Owns the shared quad index sheet (`moho::sIndexSheet`).
   */
  extern fa::auto_ptr<CD3DIndexSheet> sIndexSheet;

  class CD3DVertexFormat;

  /**
   * Allocates one new shared vertex stream of 0x10000 vertices using the provided vertex format, replaces the
   * `sVertexStream` singleton (releasing the previous slot holder through its deleting dtor thunk).
   */
  void func_CreateSharedVertexStream(CD3DVertexFormat* vertexFormat);

  /**
   * Lazily creates the shared index sheet (size 0x18000 indices) via the device resources, replaces the `sIndexSheet`
   * singleton, locks the sheet.
   */
  void func_InitSharedIndexSheet();

  /**
   * Returns the shared index-sheet singleton, invoking
   * `func_InitSharedIndexSheet` first when the slot is empty.
   */
  CD3DIndexSheet* func_GetSharedIndexSheet();

} // namespace moho
