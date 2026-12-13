// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "CIntelGrid.h"
#include "moho/console/CConCommand.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <new>
#include <typeinfo>
#include <vector>

#include "gpg/core/containers/ArchiveSerialization.h"
#include "gpg/core/utils/Global.h"
#include "gpg/core/utils/Logging.h"
#include "legacy/math/X87Math.h"
#include "moho/math/GridPos.h"
#include "moho/sim/STIMap.h"
#include "moho/sim/STIMapReflection.h"
#include "gpg/core/reflection/StaticInitPhase.h"
#include "gpg/core/reflection/Reflection.h"

namespace moho
{
  /// Engine addition: CIntelGrid::Raster's row-major pass (same grid); off runs the binary's column loop. Live.
  bool sim_IntelRasterRows = true;
  TConVar<bool> gTConVar_sim_IntelRasterRows(
    "sim_IntelRasterRows",
    "Raster intel circles row by row instead of column by column (same grid).",
    &sim_IntelRasterRows
  );

  /// Engine addition: a same-radius intel move across cells writes only the cells the old and new circles do not
  /// share (CIntelGrid::MoveCircle), instead of the whole old circle and the whole new one. Same grid. Live.
  bool sim_IntelMoveDiff = true;
  TConVar<bool> gTConVar_sim_IntelMoveDiff(
    "sim_IntelMoveDiff",
    "An intel source moving to another cell changes only the cells its old and new circles do not share (same grid).",
    &sim_IntelMoveDiff
  );
  /// Test mode for sim_IntelMoveDiff: every move also runs the two rasters on the same starting grid and logs
  /// `INTELMOVE mismatch` when the cells, bits or changed chunks differ (copies the whole grid per move; slow).
  bool sim_IntelMoveDiffCheck = false;
  TConVar<bool> gTConVar_sim_IntelMoveDiffCheck(
    "sim_IntelMoveDiffCheck",
    "With sim_IntelMoveDiff, also run the two rasters per move and log an INTELMOVE mismatch when the grids differ "
    "(slow; for tests).",
    &sim_IntelMoveDiffCheck
  );
  bool sim_IntelGridBits = true;
  TConVar<bool> gTConVar_sim_IntelGridBits(
    "sim_IntelGridBits",
    "Intel point tests read a bit per grid cell, kept next to the cell counts (same result, 64-bit).",
    &sim_IntelGridBits
  );
} // namespace moho

namespace
{
  /**
   * Address: 0x00BF1D90 (FUN_00BF1D90, atexit destructor of the CIntelGridTypeInfo object)
   */
  [[nodiscard]] moho::CIntelGridTypeInfo* AcquireCIntelGridTypeInfo()
  {
    static moho::CIntelGridTypeInfo sInstance;
    return &sInstance;
  }

  template <class TTypeInfo>
  void ResetTypeInfoVectors(
    TTypeInfo& typeInfo
  ) noexcept
  {
    typeInfo.fields_ = fa::vector<gpg::RField>{};
    typeInfo.bases_ = fa::vector<gpg::RField>{};
  }

  // 0x005BE081..0x005BE0A7: the binary forms `1.0f / gridSize` once (divss)
  // and multiplies every coordinate by that reciprocal (mulss); it never
  // divides the coordinate itself, so the scaled value rounds like `v * (1/g)`.
  // Then the inlined floor (0x005BE0AA, 0x005BE0D6) or ceil (0x005BE103, 0x005BE130).
  [[nodiscard]] std::int32_t FloorScaledToGridCell(
    const std::int32_t value,
    const float reciprocal
  ) noexcept
  {
    return fa::FloorToIntX87(static_cast<float>(value) * reciprocal);
  }

  [[nodiscard]] std::int32_t CeilScaledToGridCell(
    const std::int32_t value,
    const float reciprocal
  ) noexcept
  {
    return fa::CeilToIntX87(static_cast<float>(value) * reciprocal);
  }

  /**
   * Address: 0x005BE080 (FUN_005BE080, func_RectToGrid)
   *
   * gpg::Rect2<int> const &, int
   *
   * IDA signature:
   * gpg::Rect2i *__usercall func_RectToGrid@<eax>(
   *   gpg::Rect2i *out@<ecx>,
   *   gpg::Rect2i *rect@<esi>,
   *   int gridSize)
   *
   * What it does:
   * Converts world-space rect bounds into grid-space bounds using floor for
   * min coordinates and ceil for max coordinates.
   */
  [[nodiscard]] gpg::Rect2i RectToGridCellBounds(
    const gpg::Rect2<int>& rect,
    const std::int32_t gridSize
  ) noexcept
  {
    const float reciprocal = 1.0f / static_cast<float>(gridSize);
    gpg::Rect2i out{};
    out.x0 = FloorScaledToGridCell(rect.x0, reciprocal);
    out.z0 = FloorScaledToGridCell(rect.z0, reciprocal);
    out.x1 = CeilScaledToGridCell(rect.x1, reciprocal);
    out.z1 = CeilScaledToGridCell(rect.z1, reciprocal);
    return out;
  }

  [[nodiscard]] gpg::RRef MakeCIntelGridRef(
    moho::CIntelGrid* const object
  ) noexcept
  {
    gpg::RRef out{};
    out.mObj = object;
    out.mType = gpg::RTypeOf<moho::CIntelGrid>();
    return out;
  }

  template <class TObject, class TBuildRef>
  [[nodiscard]] gpg::WriteArchive* WriteUnownedPointerSlot_UsingRRefBuilder(
    TObject* const* const objectSlot,
    gpg::WriteArchive* const archive,
    const gpg::RRef& ownerRef,
    TBuildRef&& buildRef
  )
  {
    if (!archive || !objectSlot) {
      return archive;
    }

    gpg::RRef pointerRef{};
    buildRef(&pointerRef, *objectSlot);
    gpg::WriteRawPointer(archive, pointerRef, gpg::TrackedPointerState::Unowned, ownerRef);
    return archive;
  }

  [[nodiscard]] moho::STIMap* ReadUnownedSTIMapPointer(
    gpg::ReadArchive* const archive,
    const gpg::RRef& ownerRef
  )
  {
    if (!archive) {
      return nullptr;
    }
    return gpg::ReadPointerSTIMap(archive, ownerRef);
  }

  /**
   * Address: 0x005089C0 (FUN_005089C0, STIMap unowned pointer write helper)
   */
  [[nodiscard]] gpg::WriteArchive* WriteUnownedSTIMapPointerVariant1(
    moho::STIMap* const* const mapSlot,
    gpg::WriteArchive* const archive,
    const gpg::RRef& ownerRef
  )
  {
    return WriteUnownedPointerSlot_UsingRRefBuilder(
      mapSlot, archive, ownerRef, [](gpg::RRef* const outRef, moho::STIMap* const value) {
      if (!outRef) {
        return;
      }
      (void)gpg::RRef_STIMap(outRef, value);
    }
    );
  }

  /**
   * Address: 0x00508A40 (FUN_00508A40, STIMap unowned pointer read helper)
   */
  [[nodiscard]] gpg::ReadArchive* ReadUnownedSTIMapPointerVariant1(
    const gpg::RRef& ownerRef,
    gpg::ReadArchive* const archive,
    moho::STIMap** const mapSlot
  )
  {
    if (mapSlot) {
      *mapSlot = ReadUnownedSTIMapPointer(archive, ownerRef);
    }
    return archive;
  }

  /**
   * Address: 0x00508A50 (FUN_00508A50, CIntelGrid RRef fill helper)
   */
  [[nodiscard]] gpg::RRef* FillCIntelGridRef(
    moho::CIntelGrid* const value,
    gpg::RRef* const outRef
  )
  {
    return gpg::RRef_CIntelGrid(outRef, value);
  }

} // namespace

namespace moho
{
  /**
   * Address: 0x00507720 (FUN_00507720, ??0CIntelGrid@Moho@@QAE@PBVSTIMap@1@H@Z)
   *
   * What it does:
   * Binds map source, allocates byte coverage grid, and sets delayed-update
   * storage to empty.
   * Address: 0x00507890 (FUN_00507890 -- a linker-retained copy of this constructor's grid allocation (`width * height`
   * bytes, zero-filled) writing a `{data, width, height}` triple; zero callers, unreachable. Formerly
   * `AllocateByteRasterZeroed` in SDelayedSubVizInfoReflection.cpp, removed 2026-09-10.) Address: 0x00507F00
   * (FUN_00507F00 -- the same allocation without the zero fill; zero callers, unreachable. Formerly
   * `AllocateByteRasterUninitialized`, removed.)
   */
  CIntelGrid::CIntelGrid(
    const STIMap* const map,
    const std::uint32_t size
  )
  {
    mMapData = const_cast<STIMap*>(map);
    const CHeightField* const heightField = mMapData ? mMapData->mHeightField.get() : nullptr;
    GPG_ASSERT(heightField != nullptr);

    const std::int32_t cellSize = static_cast<std::int32_t>(size);
    const std::int32_t width = (heightField->width - 1) / cellSize;
    const std::int32_t height = (heightField->height - 1) / cellSize;

    mWidth = static_cast<std::uint32_t>(width);
    mHeight = static_cast<std::uint32_t>(height);

    const std::size_t cellCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    // Engine addition: the change flags after the cells (`ChangedChunks`), all set.
    const std::size_t chunks = (cellCount + kChangeChunkCells - 1u) / kChangeChunkCells;
    mGrid.reset(new std::int8_t[cellCount + chunks]);
    std::memset(mGrid.get(), 0, cellCount);
    std::memset(mGrid.get() + cellCount, 1, chunks);
#if SCFA_ARCH_64BIT
    // sim_IntelGridBits: every cell is 0, so every bit is clear.
    mBitWords = (mWidth + 63u) / 64u;
    const std::size_t bitWordCount = static_cast<std::size_t>(mBitWords) * mHeight;
    mBits.reset(new std::uint64_t[bitWordCount == 0u ? 1u : bitWordCount]());
#endif

    mGridSize = size;
  }

#if SCFA_ARCH_64BIT
  void CIntelGrid::RefreshBits(
    const std::uint32_t z,
    const std::uint32_t first,
    const std::uint32_t last
  ) noexcept
  {
    const std::int8_t* const row = mGrid.get() + static_cast<std::size_t>(z) * mWidth;
    std::uint64_t* const words = mBits.get() + static_cast<std::size_t>(z) * mBitWords;
    std::uint32_t x = first;
    while (x < last) {
      const std::uint32_t wordIndex = x >> 6u;
      const std::uint32_t wordEnd = std::min(last, (wordIndex + 1u) * 64u);
      std::uint64_t set = 0u;
      std::uint64_t mask = 0u;
      for (; x < wordEnd; ++x) {
        const std::uint64_t bit = std::uint64_t{1} << (x & 63u);
        mask |= bit;
        if (row[x] != 0) {
          set |= bit;
        }
      }
      words[wordIndex] = (words[wordIndex] & ~mask) | set;
    }
  }
#endif

  /**
   * Address: 0x00508D80 (FUN_00508D80, CIntelGrid storage-release lane)
   */
  CIntelGrid::~CIntelGrid() = default;

  /**
   * Inlined into `SerConstructHelper<CIntelGrid>::Construct` 0x005073C0.
   */
  void CIntelGrid::MemberConstruct(
    gpg::ReadArchive& archive,
    const int,
    const gpg::RRef&,
    gpg::SerConstructResult& result
  )
  {
    const gpg::RRef owner{};
    STIMap* map = nullptr;
    (void)ReadUnownedSTIMapPointerVariant1(owner, &archive, &map);

    unsigned int gridSize = 0u;
    archive.ReadUInt(&gridSize);

    gpg::RRef gridRef{};
    (void)FillCIntelGridRef(new CIntelGrid(map, gridSize), &gridRef);
    result.SetUnowned(gridRef, 0u);
  }

  // `IsVisible(int, int)` (0x005BE150) is defined inline in CIntelGrid.h.

  /**
   * Address: 0x005BE180 (FUN_005BE180, ?IsVisible@CIntelGrid@Moho@@QBE_NABV?$Vector2@H@Wm3@@@Z)
   *
   * What it does:
   * Checks one integer grid cell directly against bounds and visibility storage.
   */
  bool CIntelGrid::IsVisible(
    const Wm3::Vector2i& gridCell
  ) const
  {
    const std::uint32_t x = static_cast<std::uint32_t>(gridCell.x);
    const std::uint32_t z = static_cast<std::uint32_t>(gridCell.y);
#if SCFA_ARCH_64BIT
    if (sim_IntelGridBits) {
      return x < mWidth && z < mHeight && CellBit(x, z);
    }
#endif
    return x < mWidth && z < mHeight && mGrid[z * mWidth + x] != 0;
  }

  /**
   * Address: 0x005BE1C0 (FUN_005BE1C0, ?IsVisible@CIntelGrid@Moho@@QBE_NABV?$Vector3@M@Wm3@@@Z)
   *
   * Wm3::Vector3<float> const &
   *
   * IDA signature:
   * bool __usercall Moho::CIntelGrid::IsVisible@<al>(
   *   Moho::CIntelGrid *this@<edi>,
   *   Wm3::Vector3f *position@<esi>)
   *
   * What it does:
   * Converts world-space position into one grid cell and forwards to the
   * integer-grid visibility lane.
   */
  bool CIntelGrid::IsVisible(
    const Wm3::Vec3f& position
  ) const
  {
    const GridPos gridPosition(const_cast<Wm3::Vec3f*>(&position), static_cast<int>(mGridSize));
    return IsVisible(gridPosition.x, gridPosition.z);
  }

  /**
   * Address: 0x005BE210 (FUN_005BE210, ?IsVisible@CIntelGrid@Moho@@QBE_NABV?$Rect2@H@gpg@@_N@Z)
   *
   * gpg::Rect2<int> const &, bool
   *
   * IDA signature:
   * bool __usercall Moho::CIntelGrid::IsVisible@<al>(Moho::CIntelGrid *this@<eax>, gpg::Rect2i *rect@<ecx>)
   *
   * What it does:
   * Converts world-space rectangle to grid-cell bounds and returns true when any
   * covered cell in the intel grid is non-zero.
   */
  bool CIntelGrid::IsVisible(
    const gpg::Rect2<int>& rect,
    const bool /*unused*/
  ) const
  {
    if (!mGrid || mGridSize == 0u || mWidth == 0u || mHeight == 0u) {
      return false;
    }

    const gpg::Rect2i gridRect = RectToGridCellBounds(rect, static_cast<std::int32_t>(mGridSize));

    const std::int32_t minX = std::max<std::int32_t>(0, gridRect.x0);
    const std::int32_t minZ = std::max<std::int32_t>(0, gridRect.z0);
    const std::int32_t maxX = std::min<std::int32_t>(gridRect.x1, static_cast<std::int32_t>(mWidth));
    const std::int32_t maxZ = std::min<std::int32_t>(gridRect.z1, static_cast<std::int32_t>(mHeight));
    if (minX >= maxX || minZ >= maxZ) {
      return false;
    }

    for (std::int32_t z = minZ; z < maxZ; ++z) {
      const std::size_t rowBase = static_cast<std::size_t>(z) * static_cast<std::size_t>(mWidth);
      for (std::int32_t x = minX; x < maxX; ++x) {
        const std::size_t index = rowBase + static_cast<std::size_t>(x);
        // STRICTLY positive, and the asymmetry with the point overloads above
        // is deliberate in the original. This scan is
        // `while (*(char *)(...) <= 0) ++x;` -- a SIGNED compare that keeps
        // walking on a negative cell -- while the point overloads at
        // 0x005BE150 and 0x005BE1C0 genuinely use `test al,al` / `setne`.
        //
        // It matters because `mGrid` is `std::int8_t` and `Raster` applies
        // `cell += ±1`, so an unbalanced SubViz can drive a cell below zero.
        // Reading that as visible handed coverage to `ReconCanDetect`'s rect
        // queries (the decal and terrain-fog reveals) over ground no army was
        // actually watching.
        if (mGrid[index] > 0) {
          return true;
        }
      }
    }
    return false;
  }

  /**
   * Address: 0x00507670 (FUN_00507670, ?AddCircle@CIntelGrid@Moho@@QAEXABV?$Vector3@M@Wm3@@I@Z)
   */
  void CIntelGrid::AddCircle(
    const Wm3::Vec3f& position,
    const std::uint32_t radius
  )
  {

    Raster(position, radius / mGridSize, true);
  }

  /**
   * Address: 0x00507690 (FUN_00507690, ?SubtractCircle@CIntelGrid@Moho@@QAEXABV?$Vector3@M@Wm3@@I@Z)
   */
  void CIntelGrid::SubtractCircle(
    const Wm3::Vec3f& position,
    const std::uint32_t radius
  )
  {
    Raster(position, radius / mGridSize, false);
  }

  /**
   * Address: 0x005077B0 (FUN_005077B0, ?Tick@CIntelGrid@Moho@@QAEXH@Z)
   */
  void CIntelGrid::Tick(
    const std::int32_t dTicks
  )
  {
    if (mUpdateList.empty()) {
      return;
    }

    for (SDelayedSubVizInfo* update = mUpdateList.begin(); update != mUpdateList.end();) {
      update->mTicksTilUpdate -= dTicks;
      if (update->mTicksTilUpdate > 0) {
        ++update;
        continue;
      }

      const auto radiusInCells = static_cast<std::uint32_t>(update->mRadius / static_cast<float>(mGridSize));
      Raster(update->mLastPos, radiusInCells, false);

      // `erase(pos)` (0x00507A50, cited on Vector.h): shift the tail down, drop the end.
      update = mUpdateList.erase(update);
    }
  }

  /**
   * Address: 0x00507880 (FUN_00507880, ?UpdateChecksum@CIntelGrid@Moho@@QAEXAAVMD5Context@gpg@@@Z)
   */
  void CIntelGrid::UpdateChecksum(
    gpg::MD5Context& /*context*/
  )
  {
    // Binary implementation is an explicit no-op (`retn`).
  }

  /**
   * Address: 0x005072D0 (FUN_005072D0,
   * ?MemberSaveConstructArgs@CIntelGrid@Moho@@AAEXAAVWriteArchive@gpg@@HABVRRef@4@AAVSerSaveConstructArgsResult@4@@Z)
   */
  void CIntelGrid::MemberSaveConstructArgs(
    gpg::WriteArchive& archive,
    int /*version*/,
    const gpg::RRef& ownerRef,
    gpg::SerSaveConstructArgsResult& result
  )
  {
    (void)WriteUnownedSTIMapPointerVariant1(&mMapData, &archive, ownerRef);
    archive.WriteInt(static_cast<std::int32_t>(mGridSize));
    result.SetUnowned(0);
  }

  namespace
  {
    // Limits of the row-major traversal: inputs where `gridPos.z +/- leg` cannot overflow and the per-column and
    // per-row buffers fit. Anything else runs the binary's column loop.
    constexpr std::int32_t kRowMajorMaxColumns = 1024;
    constexpr std::int32_t kRowMajorMaxRows = 1024;
    constexpr std::int32_t kRowMajorMaxRadius = 1 << 15;
    constexpr std::int32_t kRowMajorMaxCenter = 1 << 24;

    /// One circle as `Raster` places it: its grid cell, its cell radius and the columns [x, xMax) it covers, with the
    /// binary's clamps. `x >= xMax` means the binary returns before touching anything.
    struct CircleFrame
    {
      GridPos gridPos{};
      std::int32_t radius = 0;
      std::int32_t x = 0;
      std::int32_t xMax = 0;

      [[nodiscard]] bool Empty() const noexcept
      {
        return x >= xMax;
      }
    };

    [[nodiscard]] CircleFrame FrameCircle(
      const Wm3::Vec3f& position,
      const std::uint32_t radiusInCells,
      const std::uint32_t gridSize,
      const std::int32_t width
    ) noexcept
    {
      CircleFrame frame;
      Wm3::Vec3f mutablePos = position;
      frame.gridPos = GridPos(&mutablePos, static_cast<std::int32_t>(gridSize));
      frame.radius = static_cast<std::int32_t>(radiusInCells);

      frame.x = frame.gridPos.x - frame.radius;
      if (frame.x >= width) {
        frame.x = width;
      }
      if (frame.x < 0) {
        frame.x = 0;
      }

      frame.xMax = width;
      if (frame.gridPos.x + frame.radius < width) {
        frame.xMax = frame.gridPos.x + frame.radius;
      }
      if (frame.xMax < 0) {
        frame.xMax = 0;
      }
      return frame;
    }

    /// Engine addition (`ChangedChunks`): every chunk the circle's rows can touch (each column's rows lie within
    /// `gridPos.z +- radius`). Only a server's view code reads them.
    void MarkCircleChunks(
      const CircleFrame& frame,
      const std::int32_t width,
      const std::int32_t height,
      std::uint8_t* const chunks
    ) noexcept
    {
      const std::int64_t zLo =
        std::clamp<std::int64_t>(static_cast<std::int64_t>(frame.gridPos.z) - frame.radius, 0, height);
      const std::int64_t zHi =
        std::clamp<std::int64_t>(static_cast<std::int64_t>(frame.gridPos.z) + frame.radius, 0, height);
      if (zLo < zHi) {
        const auto firstChunk = static_cast<std::size_t>((zLo * width + frame.x) / CIntelGrid::kChangeChunkCells);
        const auto lastChunk =
          static_cast<std::size_t>(((zHi - 1) * width + frame.xMax - 1) / CIntelGrid::kChangeChunkCells);
        for (std::size_t chunk = firstChunk; chunk <= lastChunk; ++chunk) {
          chunks[chunk] = 1u;
        }
      }
    }

    /// One column's covered rows `[zBegin, zEnd)`: the binary's per-column computation verbatim. Every traversal
    /// goes through it.
    void ColumnSpan(
      const CircleFrame& frame,
      const std::int32_t height,
      const std::int32_t columnXDistance,
      std::int32_t& zBegin,
      std::int32_t& zEnd
    ) noexcept
    {
      const std::int32_t radiusSq = frame.radius * frame.radius;
      const std::int32_t leg =
        static_cast<std::int32_t>(std::sqrt(static_cast<float>(radiusSq - columnXDistance * columnXDistance)));

      zBegin = frame.gridPos.z - leg;
      if (zBegin >= height) {
        zBegin = height;
      }
      if (zBegin < 0) {
        zBegin = 0;
      }

      zEnd = frame.gridPos.z + leg;
      if (zEnd >= height) {
        zEnd = height;
      }
      if (zEnd < 0) {
        zEnd = 0;
      }
    }

    /// A circle's covered cells as one column span `[first, last)` (grid columns) per row, rows
    /// `[zFirst, zFirst + count)`.
    struct CircleRows
    {
      std::int32_t zFirst = 0;
      std::int32_t count = 0;
      std::int32_t first[kRowMajorMaxRows];
      std::int32_t last[kRowMajorMaxRows];
    };

    /**
     * The binary walks a circle column by column (outer x, inner z; the fallback loop in `Raster`), so every
     * write strides `width` bytes -- a new cache line per cell on the 1024-wide grids of a large map. This turns
     * the same covered set into row spans. Returns false where the row-major limits do not hold.
     *
     * Why the row spans are the identical set:
     *  - every column's span comes from `ColumnSpan` over the same `xDistance` sequence (one `sqrt` per column
     *    on the same operand, as the binary);
     *  - a row's covered columns are found by binary search, which needs the predicate `zBegin[c] <= z < zEnd[c]`
     *    to be monotone on each side of the widest column: `leg` is non-increasing in `|xDistance|` (int->float,
     *    IEEE sqrt and truncation are all monotone) and the clamps are monotone, so the spans are nested
     *    intervals widening towards the centre column.
     * Each covered cell receives exactly one change per raster, and int8 addition modulo 256 commutes, so the
     * order of the writes does not matter. Nothing on the sim thread reads the grid mid-call (the render
     * thread's fog queries can see a half-applied circle in either order; the grids are not checksummed --
     * `UpdateChecksum` is a no-op).
     */
    [[nodiscard]] bool RowsOf(
      const CircleFrame& frame,
      const std::int32_t height,
      CircleRows& out
    ) noexcept
    {
      const std::int32_t columnCount = frame.xMax - frame.x;
      if (
        columnCount > kRowMajorMaxColumns || frame.radius < 0 || frame.radius > kRowMajorMaxRadius ||
        frame.gridPos.z < -kRowMajorMaxCenter || frame.gridPos.z > kRowMajorMaxCenter
      ) {
        return false;
      }

      std::int32_t zBegin[kRowMajorMaxColumns];
      std::int32_t zEnd[kRowMajorMaxColumns];
      std::int32_t widest = 0;
      std::int32_t xDistance = frame.gridPos.x - frame.x;
      for (std::int32_t column = 0; column < columnCount; ++column, --xDistance) {
        ColumnSpan(frame, height, xDistance, zBegin[column], zEnd[column]);
        if (zEnd[column] - zBegin[column] > zEnd[widest] - zBegin[widest]) {
          widest = column;
        }
      }

      const std::int32_t rows = zEnd[widest] - zBegin[widest];
      if (rows > kRowMajorMaxRows) {
        return false;
      }
      out.zFirst = zBegin[widest];
      out.count = rows > 0 ? rows : 0;

      for (std::int32_t row = 0; row < out.count; ++row) {
        const std::int32_t z = out.zFirst + row;
        const auto covers = [&](const std::int32_t column) {
          return zBegin[column] <= z && z < zEnd[column];
        };

        // Coverage rises over [0, widest] and falls over [widest, columnCount).
        std::int32_t first = 0;
        for (std::int32_t count = widest; count > 0;) {
          const std::int32_t step = count / 2;
          if (!covers(first + step)) {
            first += step + 1;
            count -= step + 1;
          } else {
            count = step;
          }
        }
        std::int32_t last = widest + 1;
        for (std::int32_t count = columnCount - last; count > 0;) {
          const std::int32_t step = count / 2;
          if (covers(last + step)) {
            last += step + 1;
            count -= step + 1;
          } else {
            count = step;
          }
        }

        out.first[row] = frame.x + first;
        out.last[row] = frame.x + last;
      }
      return true;
    }
  } // namespace

  /**
   * Address: 0x00507540 (FUN_00507540, ?Raster@CIntelGrid@Moho@@AAEXABV?$Vector3@M@Wm3@@I_N@Z)
   */
  void CIntelGrid::Raster(
    const Wm3::Vec3f& position,
    const std::uint32_t radiusInCells,
    const bool doAdd
  )
  {
    const std::int32_t width = static_cast<std::int32_t>(mWidth);
    const std::int32_t height = static_cast<std::int32_t>(mHeight);
    const CircleFrame frame = FrameCircle(position, radiusInCells, mGridSize, width);
    if (frame.Empty()) {
      return;
    }

    // Engine addition: the chunks this circle can touch, before the writes below.
    MarkCircleChunks(frame, width, height, ChangedChunks());

    const std::int8_t cellDelta = static_cast<std::int8_t>(doAdd ? 1 : -1);

    if (sim_IntelRasterRows) {
      CircleRows rows;
      if (RowsOf(frame, height, rows)) {
        for (std::int32_t row = 0; row < rows.count; ++row) {
          const std::int32_t z = rows.zFirst + row;
          std::int8_t* const cells = mGrid.get() + static_cast<std::size_t>(z) * mWidth;
          for (std::int32_t column = rows.first[row]; column < rows.last[row]; ++column) {
            cells[column] = static_cast<std::int8_t>(cells[column] + cellDelta);
          }
#if SCFA_ARCH_64BIT
          if (rows.first[row] < rows.last[row]) {
            RefreshBits(
              static_cast<std::uint32_t>(z),
              static_cast<std::uint32_t>(rows.first[row]),
              static_cast<std::uint32_t>(rows.last[row])
            );
          }
#endif
        }
        return;
      }
    }

    std::int32_t xDistance = frame.gridPos.x - frame.x;
    for (std::int32_t x = frame.x; x < frame.xMax; ++x, --xDistance) {
      std::int32_t z = 0;
      std::int32_t zMax = 0;
      ColumnSpan(frame, height, xDistance, z, zMax);

      for (; z < zMax; ++z) {
        std::int8_t& cell = mGrid[x + z * width];
        cell = static_cast<std::int8_t>(cell + cellDelta);
#if SCFA_ARCH_64BIT
        RefreshBits(static_cast<std::uint32_t>(z), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(x) + 1u);
#endif
      }
    }
  }

  void CIntelGrid::MoveCircle(
    const Wm3::Vec3f& from,
    const Wm3::Vec3f& to,
    const std::uint32_t radius
  )
  {
    if (!sim_IntelMoveDiffCheck) {
      MoveCircleDiff(from, to, radius);
      return;
    }

    // The grid buffer holds the cells and, after them, the changed-chunk bytes.
    const std::size_t gridBytes = static_cast<std::size_t>(mWidth) * mHeight + ChangeChunkCount();
    const std::vector<std::int8_t> start(mGrid.get(), mGrid.get() + gridBytes);
#if SCFA_ARCH_64BIT
    const std::size_t bitWords = static_cast<std::size_t>(mHeight) * mBitWords;
    const std::vector<std::uint64_t> startBits(mBits.get(), mBits.get() + bitWords);
#endif

    MoveCircleDiff(from, to, radius);
    const std::vector<std::int8_t> diffCells(mGrid.get(), mGrid.get() + gridBytes);
#if SCFA_ARCH_64BIT
    const std::vector<std::uint64_t> diffBits(mBits.get(), mBits.get() + bitWords);
    std::copy(startBits.begin(), startBits.end(), mBits.get());
#endif
    std::copy(start.begin(), start.end(), mGrid.get());

    SubtractCircle(from, radius);
    AddCircle(to, radius);

    const bool cellsSame = std::equal(diffCells.begin(), diffCells.end(), mGrid.get());
#if SCFA_ARCH_64BIT
    const bool bitsSame = std::equal(diffBits.begin(), diffBits.end(), mBits.get());
#else
    const bool bitsSame = true;
#endif
    if (!cellsSame || !bitsSame) {
      gpg::Logf(
        "INTELMOVE mismatch: grid %ux%u cell size %u radius %u from (%.3f, %.3f) to (%.3f, %.3f) cells %s bits %s",
        mWidth,
        mHeight,
        mGridSize,
        radius,
        static_cast<double>(from.x),
        static_cast<double>(from.z),
        static_cast<double>(to.x),
        static_cast<double>(to.z),
        cellsSame ? "same" : "differ",
        bitsSame ? "same" : "differ"
      );
    }
  }

  void CIntelGrid::MoveCircleDiff(
    const Wm3::Vec3f& from,
    const Wm3::Vec3f& to,
    const std::uint32_t radius
  )
  {
    const std::uint32_t radiusInCells = radius / mGridSize;
    const std::int32_t width = static_cast<std::int32_t>(mWidth);
    const std::int32_t height = static_cast<std::int32_t>(mHeight);
    const CircleFrame before = FrameCircle(from, radiusInCells, mGridSize, width);
    const CircleFrame after = FrameCircle(to, radiusInCells, mGridSize, width);

    CircleRows rowsBefore;
    CircleRows rowsAfter;
    if (
      !sim_IntelRasterRows || (!before.Empty() && !RowsOf(before, height, rowsBefore)) ||
      (!after.Empty() && !RowsOf(after, height, rowsAfter))
    ) {
      Raster(from, radiusInCells, false);
      Raster(to, radiusInCells, true);
      return;
    }

    // The chunks both rasters would mark (marking is idempotent, so the union is the same).
    if (!before.Empty()) {
      MarkCircleChunks(before, width, height, ChangedChunks());
    }
    if (!after.Empty()) {
      MarkCircleChunks(after, width, height, ChangedChunks());
    }

    // An empty circle has no rows (count 0). Rows of only one circle get that circle's whole span.
    std::int32_t zLo = std::numeric_limits<std::int32_t>::max();
    std::int32_t zHi = std::numeric_limits<std::int32_t>::min();
    for (const CircleRows* const rows : {&rowsBefore, &rowsAfter}) {
      if (rows->count > 0) {
        zLo = std::min(zLo, rows->zFirst);
        zHi = std::max(zHi, rows->zFirst + rows->count);
      }
    }

    // A cell both circles cover gets -1 then +1 from the two rasters: unchanged. The others get one change each:
    // -1 where only the old circle reaches, +1 where only the new one does. int8 addition modulo 256 commutes, and
    // the bits are a function of the final cells, so refreshing the changed cells' bits gives the same bits.
    for (std::int32_t z = zLo; z < zHi; ++z) {
      std::int32_t a0 = 0;
      std::int32_t a1 = 0;
      std::int32_t b0 = 0;
      std::int32_t b1 = 0;
      if (const std::int32_t row = z - rowsBefore.zFirst; row >= 0 && row < rowsBefore.count) {
        a0 = rowsBefore.first[row];
        a1 = rowsBefore.last[row];
      }
      if (const std::int32_t row = z - rowsAfter.zFirst; row >= 0 && row < rowsAfter.count) {
        b0 = rowsAfter.first[row];
        b1 = rowsAfter.last[row];
      }
      if (a0 == b0 && a1 == b1) {
        continue;
      }

      std::int8_t* const cells = mGrid.get() + static_cast<std::size_t>(z) * mWidth;
      const auto apply = [&](const std::int32_t lo, const std::int32_t hi, const std::int8_t delta) {
        if (lo >= hi) {
          return;
        }
        for (std::int32_t column = lo; column < hi; ++column) {
          cells[column] = static_cast<std::int8_t>(cells[column] + delta);
        }
#if SCFA_ARCH_64BIT
        RefreshBits(static_cast<std::uint32_t>(z), static_cast<std::uint32_t>(lo), static_cast<std::uint32_t>(hi));
#endif
      };

      // [a0, a1) minus [b0, b1), then [b0, b1) minus [a0, a1): at most two pieces each, all four disjoint. An
      // empty span (equal ends) leaves the other one whole.
      apply(a0, std::min(a1, b0), -1);
      apply(std::max(a0, b1), a1, -1);
      apply(b0, std::min(b1, a0), 1);
      apply(std::max(b0, a1), b1, 1);
    }
  }

  /**
   * Address: 0x005070D0 (FUN_005070D0, Moho::CIntelGridTypeInfo::CIntelGridTypeInfo)
   */
  CIntelGridTypeInfo::CIntelGridTypeInfo()
    : gpg::RType()
  {
    gpg::PreRegisterRType(typeid(CIntelGrid), this);
  }

  /**
   * Address: 0x00507160 (FUN_00507160, gpg::RType::~RType thunk)
   */
  CIntelGridTypeInfo::~CIntelGridTypeInfo() = default;

  /**
   * Address: 0x00507150 (FUN_00507150, Moho::CIntelGridTypeInfo::GetName)
   */
  const char* CIntelGridTypeInfo::GetName() const
  {
    return "CIntelGrid";
  }

  /**
   * Address: 0x00507130 (FUN_00507130, Moho::CIntelGridTypeInfo::Init)
   */
  void CIntelGridTypeInfo::Init()
  {
    size_ = sizeof(CIntelGrid);
    gpg::RType::Init();
    Finish();
  }

  /**
   * Address: 0x00BC7920 (FUN_00BC7920, register_CIntelGridTypeInfo)
   */
  void register_CIntelGridTypeInfo()
  {
    (void)AcquireCIntelGridTypeInfo();
  }
} // namespace moho

namespace gpg
{
  /**
   * Address: 0x00509200 (FUN_00509200, gpg::RRef_CIntelGrid)
   */
  gpg::RRef* RRef_CIntelGrid(
    gpg::RRef* const outRef,
    moho::CIntelGrid* const value
  )
  {
    if (!outRef) {
      return nullptr;
    }

    *outRef = MakeCIntelGridRef(value);
    return outRef;
  }
} // namespace gpg

namespace
{
  struct CIntelGridReflectionBootstrap
  {
    CIntelGridReflectionBootstrap()
    {
      moho::register_CIntelGridTypeInfo();
    }
  };

  [[maybe_unused]] CIntelGridReflectionBootstrap gCIntelGridReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls gpg::LookupRType. See StaticInitPhase.h.
GPG_PREREGISTER_INIT(
  register_CIntelGridTypeInfo_d0037a,
  moho::register_CIntelGridTypeInfo
)

namespace moho
{
  /**
   * `gpg::SerSaveConstructHelper<CIntelGrid>`, vtable 0x00E0D7B4.
   *
   * Address: 0x00BC7940 (FUN_00BC7940 -- constructs the global and registers its destructor.)
   * Address: 0x00BF1DF0 (FUN_00BF1DF0 -- the global's destructor.)
   * Address: 0x00507210 (FUN_00507210 -- an unreferenced out-of-line copy of the constructor.)
   * Address: 0x00507D60 (FUN_00507D60 -- `Init`.)
   * Address: 0x00507240 (FUN_00507240 -- `SaveConstructArgs`, a forward to `MemberSaveConstructArgs`.)
   */
  struct CIntelGridSaveConstruct : gpg::SerSaveConstructHelper<CIntelGrid>
  {};

  /**
   * `gpg::SerConstructHelper<CIntelGrid>`, vtable 0x00E0D7C4.
   *
   * Address: 0x00BC7970 (FUN_00BC7970 -- constructs the global and registers its destructor.)
   * Address: 0x00BF1E20 (FUN_00BF1E20 -- the global's destructor.)
   * Address: 0x00507330 (FUN_00507330 -- an unreferenced out-of-line copy of the constructor.)
   * Address: 0x00507DE0 (FUN_00507DE0 -- `Init`.)
   * Address: 0x005073C0 (FUN_005073C0 -- `Construct`, `MemberConstruct` inlined.)
   * Address: 0x005089F0 (FUN_005089F0 -- `Delete`.)
   */
  struct CIntelGridConstruct : gpg::SerConstructHelper<CIntelGrid>
  {};
} // namespace moho

namespace
{
  // Address: 0x010A9F44 -- process-global `CIntelGridSaveConstruct` singleton.
  moho::CIntelGridSaveConstruct gCIntelGridSaveConstruct;

  // Address: 0x010A9EC8 -- process-global `CIntelGridConstruct` singleton.
  moho::CIntelGridConstruct gCIntelGridConstruct;
} // namespace

namespace moho
{
  /**
   * `gpg::SerSaveLoadHelper<CIntelGrid>`, vtable 0x00E0D7D4.
   *
   * Address: 0x00BC79B0 (FUN_00BC79B0 -- constructs the global and registers its destructor.)
   * Address: 0x00BF1E50 (FUN_00BF1E50 -- the global's destructor.)
   * Address: 0x005074B0 (FUN_005074B0 -- an unreferenced out-of-line copy of the constructor.)
   * Address: 0x00507E60 (FUN_00507E60 -- `Init`.)
   * Address: 0x00507490 (FUN_00507490 -- `Deserialize`, `MemberDeserialize` inlined.)
   * Address: 0x005074A0 (FUN_005074A0 -- `Serialize`, `MemberSerialize` inlined.)
   */
  struct CIntelGridSerializer : gpg::SerSaveLoadHelper<CIntelGrid>
  {};
} // namespace moho

namespace
{
  // Address: 0x010A9EB4 -- process-global `CIntelGridSerializer` singleton.
  moho::CIntelGridSerializer gCIntelGridSerializer;
} // namespace
