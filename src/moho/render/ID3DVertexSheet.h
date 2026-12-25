// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  class CD3DDevice;
  class ID3DVertexFormat;
  class ID3DVertexStream;

  class ID3DVertexSheet
  {
  public:
    ID3DVertexSheet();

    virtual ~ID3DVertexSheet();

    /**
     * Deletes this wrapper through the virtual destructor path.
     */
    virtual void Destroy() = 0;

    /**
     * Returns the owning D3D device wrapper lane.
     */
    virtual CD3DDevice* GetDevice() = 0;

    /**
     * Returns one retained vertex-sheet mode token.
     */
    virtual std::uint32_t Func3() const = 0;

    /**
     * Returns the retained vertex-format wrapper lane.
     */
    virtual ID3DVertexFormat* GetFormat() = 0;

    /**
     * Returns one retained per-stream frequency token.
     */
    virtual int Func5() const = 0;

    /**
     * int
     *
     * Applies one frequency token across all live owned vertex streams.
     */
    virtual bool Func6(int streamFrequencyToken) = 0;

    /**
     * Returns the number of retained vertex-stream lanes.
     */
    virtual int GetStreamCount() const = 0;

    /**
     * Returns one retained vertex-stream lane by stream index.
     */
    virtual ID3DVertexStream* GetVertStream(std::uint32_t streamIndex) = 0;

    /**
     * Binds the retained format and each retained vertex stream on the active device.
     */
    virtual void Func9() = 0;
  };
} // namespace moho
