// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/textures/SBatchTextureData.h"

#include <algorithm>

namespace moho
{
  scfa::RType* SBatchTextureData::sType = nullptr;

  bool BuildBatchTextureDataFromRows(
    SBatchTextureData& outData,
    const std::uint32_t width,
    const std::uint32_t height,
    const void* const sourceBlocks,
    const std::uint32_t sourcePitchBytes
  )
  {
    if (width == 0 || height == 0 || sourceBlocks == nullptr) {
      return false;
    }

    outData.mWidth = width;
    outData.mHeight = height;

    const std::size_t encodedRowBytes = static_cast<std::size_t>(16u * DXT_BlockCount(width));
    const std::size_t encodedRows = static_cast<std::size_t>(DXT_BlockCount(height));
    const std::size_t totalEncodedBytes = encodedRows * encodedRowBytes;

    outData.mDxt5Blocks.resize(totalEncodedBytes);
    std::uint8_t* const destination = outData.mDxt5Blocks.begin();
    const std::uint8_t* sourceRow = static_cast<const std::uint8_t*>(sourceBlocks);

    if (sourcePitchBytes == encodedRowBytes) {
      // Raw texture blob copy from the locked, unpitched source.
      std::copy_n(sourceRow, totalEncodedBytes, destination);
      return true;
    }

    std::uint8_t* destinationRow = destination;
    // Raw texture row blob copies from the locked, pitched source.
    for (std::size_t row = 0; row < encodedRows; ++row) {
      std::copy_n(sourceRow, encodedRowBytes, destinationRow);
      destinationRow += encodedRowBytes;
      sourceRow += sourcePitchBytes;
    }
    return true;
  }

  bool CopyBatchTextureDataFromMemBuffer(
    SBatchTextureData& outData,
    const scfa::MemBuffer<char>& sourceBuffer
  )
  {
    if (sourceBuffer.mBegin == nullptr) {
      return false;
    }

    const std::size_t sourceBytes = sourceBuffer.Size();
    outData.mDxt5Blocks.resize(sourceBytes);
    // Raw DXT block blob copy from the source memory buffer.
    std::copy_n(sourceBuffer.mBegin, sourceBytes, outData.mDxt5Blocks.begin());
    return true;
  }
} // namespace moho
