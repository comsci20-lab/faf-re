// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A picture of another size than its window (Head::mFitted, src/scfa/gal/FitPass.h) on real Direct3D 11, Direct3D 12
// and Vulkan devices, with a window that is shown only where that matters. What the window gets is read from the file
// that the renderers write for diagnostics (SCFA_GAL_DUMP_DIR), and compared with the same filters worked out here. A
// renderer without a device on this computer is skipped.

#include <gtest/gtest.h>

#include <Windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "platform/EnvNames.h"
#include "scfa/gal/DepthStencilTargetContext.hpp"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/FitPass.h"
#include "scfa/gal/Head.hpp"
#include "scfa/gal/PlacedResources.h"
#include "scfa/gal/RenderTargetContext.hpp"
#include "scfa/view/ScreenSpaces.h"

namespace
{
  using scfa::gal::Device;
  using scfa::gal::DeviceApi;
  using scfa::gal::DeviceContext;
  using scfa::gal::Head;
  using scfa::view::Area;
  using scfa::view::Extent;
  using scfa::view::ScreenSpaces;

  using Color = std::array<double, 3>; // blue, green, red, 0 to 255

  /**
   * An image in main memory, for what is drawn and for what the window should get.
   */
  struct Image
  {
    Extent size;
    std::vector<Color> pixels;

    explicit Image(
      const Extent extent = {}
    )
      : size(extent)
      , pixels(static_cast<std::size_t>(extent.width) * static_cast<std::size_t>(extent.height))
    {}

    [[nodiscard]] Color& At(
      const int x,
      const int y
    )
    {
      return pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(size.width) + static_cast<std::size_t>(x)];
    }

    /**
     * The pixel, or the nearest one at the edge.
     */
    [[nodiscard]] const Color& Near(
      const int x,
      const int y
    ) const
    {
      const int column = std::clamp(x, 0, size.width - 1);
      const int row = std::clamp(y, 0, size.height - 1);
      return pixels
        [static_cast<std::size_t>(row) * static_cast<std::size_t>(size.width) + static_cast<std::size_t>(column)];
    }
  };

  /**
   * One pixel of the window, as the mean of the picture's pixels with these weights.
   */
  template <std::size_t kCount>
  [[nodiscard]] Color Weighted(
    const Image& picture,
    const int left,
    const int top,
    const std::array<double, kCount>& across,
    const std::array<double, kCount>& down
  )
  {
    Color sum{};
    for (std::size_t y = 0; y < kCount; ++y) {
      for (std::size_t x = 0; x < kCount; ++x) {
        const Color& pixel = picture.Near(left + static_cast<int>(x), top + static_cast<int>(y));
        for (std::size_t channel = 0; channel < sum.size(); ++channel) {
          sum[channel] += pixel[channel] * across[x] * down[y];
        }
      }
    }
    return sum;
  }

  [[nodiscard]] std::array<double, 2> LinearWeights(
    const double f
  )
  {
    return {1.0 - f, f};
  }

  [[nodiscard]] std::array<double, 4> CatmullRomWeights(
    const double f
  )
  {
    return {
      f * (-0.5 + f * (1.0 - 0.5 * f)),
      1.0 + f * f * (-2.5 + 1.5 * f),
      f * (0.5 + f * (2.0 - 1.5 * f)),
      f * f * (-0.5 + 0.5 * f)
    };
  }

  /**
   * Catmull-Rom, from the pixel `left`, `top` on, without the corners.
   */
  [[nodiscard]] Color CatmullRom(
    const Image& picture,
    const int left,
    const int top,
    const double fx,
    const double fy
  )
  {
    const std::array<double, 4> across = CatmullRomWeights(fx);
    const std::array<double, 4> down = CatmullRomWeights(fy);
    const std::array<double, 4> acrossOuter{across[0], 0.0, 0.0, across[3]};
    const std::array<double, 4> downOuter{down[0], 0.0, 0.0, down[3]};
    Color color = Weighted(picture, left, top, across, down);
    const Color corners = Weighted(picture, left, top, acrossOuter, downOuter);
    for (std::size_t channel = 0; channel < color.size(); ++channel) {
      color[channel] = (color[channel] - corners[channel]) / (1.0 - (across[0] + across[3]) * (down[0] + down[3]));
    }
    return color;
  }

  enum class Filter
  {
    Linear,
    CatmullRom,
    Mean,
  };

  /**
   * Each pixel within the four of the picture around it.
   */
  void HoldInRange(
    const Image& picture,
    const int left,
    const int top,
    Color& color,
    double* const past
  )
  {
    for (std::size_t channel = 0; channel < color.size(); ++channel) {
      double low = 255.0;
      double high = 0.0;
      for (int corner = 0; corner < 4; ++corner) {
        const double value = picture.Near(left + (corner & 1), top + (corner >> 1))[channel];
        low = std::min(low, value);
        high = std::max(high, value);
      }
      const double held = std::clamp(color[channel], low, high);
      if (past != nullptr) {
        *past = std::max(*past, std::abs(color[channel] - held));
      }
      color[channel] = held;
    }
  }

  /**
   * The picture through a filter on its area of a window, with black beside it.
   */
  [[nodiscard]] Image FitInto(
    const Image& picture,
    const Extent window,
    const Filter filter
  )
  {
    const Area area = ScreenSpaces(window, picture.size).PictureArea();
    const double wide = static_cast<double>(picture.size.width) / area.width;
    const double high = static_cast<double>(picture.size.height) / area.height;
    Image image(window);
    for (int y = 0; y < area.height; ++y) {
      for (int x = 0; x < area.width; ++x) {
        const double placeX = (x + 0.5) * wide - 0.5;
        const double placeY = (y + 0.5) * high - 0.5;
        const int left = static_cast<int>(std::floor(placeX));
        const int top = static_cast<int>(std::floor(placeY));
        Color& out = image.At(area.x + x, area.y + y);
        if (filter == Filter::Mean) {
          Color sum{};
          for (int row = static_cast<int>(std::floor(y * high)); row < (y + 1) * high; ++row) {
            for (int column = static_cast<int>(std::floor(x * wide)); column < (x + 1) * wide; ++column) {
              const double part = (std::min(column + 1.0, (x + 1) * wide) - std::max<double>(column, x * wide)) *
                (std::min(row + 1.0, (y + 1) * high) - std::max<double>(row, y * high));
              for (std::size_t channel = 0; channel < sum.size(); ++channel) {
                sum[channel] += picture.Near(column, row)[channel] * part / (wide * high);
              }
            }
          }
          out = sum;
        } else if (filter == Filter::Linear) {
          out = Weighted(picture, left, top, LinearWeights(placeX - left), LinearWeights(placeY - top));
        } else {
          out = CatmullRom(picture, left - 1, top - 1, placeX - left, placeY - top);
          HoldInRange(picture, left, top, out, nullptr);
        }
      }
    }
    return image;
  }

  [[nodiscard]] double WorstDifference(
    const Image& left,
    const Image& right
  )
  {
    if (left.size != right.size) {
      return 256.0;
    }
    double worst = 0.0;
    for (std::size_t index = 0; index < left.pixels.size(); ++index) {
      for (std::size_t channel = 0; channel < left.pixels[index].size(); ++channel) {
        worst = std::max(worst, std::abs(left.pixels[index][channel] - right.pixels[index][channel]));
      }
    }
    return worst;
  }

  /**
   * How far a row of green values goes up and down between neighbours, and the brightest of them.
   */
  struct Edges
  {
    double steepest = 0.0;
    double brightest = 0.0;
  };

  [[nodiscard]] Edges EdgesInRow(
    const Image& image,
    const int row,
    const int from,
    const int to
  )
  {
    Edges edges;
    for (int x = from; x < to; ++x) {
      const double value = image.Near(x, row)[1];
      edges.brightest = std::max(edges.brightest, value);
      edges.steepest = std::max(edges.steepest, std::abs(image.Near(x + 1, row)[1] - value));
    }
    return edges;
  }

  /**
   * The renderers write a frame each millisecond that differs, as SCFA_GAL_DUMP_MS says, into this folder.
   */
  [[nodiscard]] const std::filesystem::path& DumpFolder()
  {
    static const std::filesystem::path folder = [] {
      const std::filesystem::path own =
        std::filesystem::temp_directory_path() / ("scfa_fit_pass_" + std::to_string(::GetCurrentProcessId()));
      std::filesystem::create_directories(own / "shaders");
      return own;
    }();
    return folder;
  }

  class FitPass : public ::testing::TestWithParam<DeviceApi>
  {
  protected:
    static void SetUpTestSuite()
    {
      (void)_putenv_s(SCFA_ENV("GAL_DUMP_DIR"), DumpFolder().string().c_str());
      (void)_putenv_s(SCFA_ENV("GAL_DUMP_MS"), "1");
      (void)_putenv_s(SCFA_ENV("SHADER_CACHE_DIR"), (DumpFolder() / "shaders").string().c_str());
    }

    static void TearDownTestSuite()
    {
      std::error_code ignored;
      std::filesystem::remove_all(DumpFolder(), ignored);
    }

    void SetUp() override
    {
      mWindow = NewWindow();
      ASSERT_NE(mWindow, nullptr);
    }

    [[nodiscard]] static HWND NewWindow()
    {
      return ::CreateWindowExW(
        WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP, 0, 0, 64, 64, nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr
      );
    }

    void TearDown() override
    {
      Device::DestroyInstance();
      scfa::gal::gVulkanScaledPresent = true;
      for (const HWND window : {mWindow, mSecondWindow}) {
        if (window != nullptr) {
          (void)::DestroyWindow(window);
        }
      }
    }

    void SizeWindow(
      const Extent window
    ) const
    {
      (void)::SetWindowPos(mWindow, nullptr, 0, 0, window.width, window.height, SWP_NOZORDER | SWP_NOACTIVATE);
    }

    /**
     * A picture fitted into the window, or a plain window that shows its own pixels.
     */
    [[nodiscard]] DeviceContext Context(
      const Extent picture,
      const Extent window,
      const bool fitted = true
    ) const
    {
      SizeWindow(window);
      DeviceContext context(GetParam());
      Head head(
        mWindow,
        mWindow,
        fitted, // full screen
        static_cast<std::uint32_t>(picture.width),
        static_cast<std::uint32_t>(picture.height),
        60U
      );
      head.mFitted = fitted;
      context.AddHead(head);
      return context;
    }

    /**
     * False, with the reason, where there is no device to test on.
     */
    [[nodiscard]] bool Start(
      const Extent picture,
      const Extent window,
      const bool fitted = true
    )
    {
      DeviceContext context = Context(picture, window, fitted);
      try {
        Device::Create(&context);
      } catch (const std::exception& error) {
        mWhy = error.what();
        EXPECT_FALSE(fitted && Start(window, window, false)) << "only a picture to fit is refused: " << mWhy;
        return false;
      }
      mDevice = Device::GetInstance();
      mDrawn = Image(picture);
      return true;
    }

    void Reset(
      const Extent picture,
      const Extent window,
      const bool fitted = true
    )
    {
      DeviceContext context = Context(picture, window, fitted);
      mDevice->Reset(&context);
      mDrawn = Image(picture);
    }

    /**
     * Draws a rectangle of one colour, 0xRRGGBB, here and on the device.
     */
    void Fill(
      const Area& area,
      const std::uint32_t color
    )
    {
      D3DVIEWPORT9 viewport{};
      viewport.X = static_cast<DWORD>(area.x);
      viewport.Y = static_cast<DWORD>(area.y);
      viewport.Width = static_cast<DWORD>(area.width);
      viewport.Height = static_cast<DWORD>(area.height);
      viewport.MaxZ = 1.0f;
      mDevice->SetViewport(&viewport);
      mDevice->Clear(true, false, false, 0xFF000000U | color, 1.0f, 0);
      for (int y = area.y; y < area.y + area.height; ++y) {
        for (int x = area.x; x < area.x + area.width; ++x) {
          mDrawn.At(x, y) = {
            static_cast<double>(color & 0xFFU),
            static_cast<double>((color >> 8U) & 0xFFU),
            static_cast<double>((color >> 16U) & 0xFFU)
          };
        }
      }
    }

    void FillAll(
      const std::uint32_t color
    )
    {
      Fill({0, 0, mDrawn.size.width, mDrawn.size.height}, color);
    }

    /**
     * Light strokes one and two pixels wide on a dark panel, a dark one on a light panel, and marks at the edges.
     */
    void DrawTextLikeStrokes()
    {
      const Extent size = mDrawn.size;
      FillAll(0x203040);
      for (int stroke = 0; stroke < 9; ++stroke) {
        Fill({20 + 7 * stroke, 20, 1 + stroke % 2, 40}, 0xE0E8F0);
        Fill({20, 70 + 5 * stroke, 60, 1}, 0xFFFFFF);
      }
      Fill({110, 20, 80, 60}, 0xC0C8D0);
      for (int stroke = 0; stroke < 9; ++stroke) {
        Fill({115 + 8 * stroke, 25, 1, 50}, 0x000000);
      }
      Fill({0, 0, 2, 2}, 0xFFFF00);
      Fill({size.width - 2, size.height - 2, 2, 2}, 0x00FFFF);
      Fill({size.width - 1, 0, 1, size.height / 2}, 0xFF0000);
      Fill({0, size.height - 1, size.width / 2, 1}, 0x00FF00);
    }

    /**
     * Ends the frame, and gives what the window got.
     */
    [[nodiscard]] Image Shown()
    {
      for (const auto& file : std::filesystem::directory_iterator(DumpFolder())) {
        if (file.is_regular_file()) {
          std::filesystem::remove(file);
        }
      }
      ::Sleep(40); // Windows' clock for the next file ticks every 16 ms
      mDevice->Present();
      EXPECT_EQ(mDevice->TestCooperativeLevel(), 0);
      for (const auto& file : std::filesystem::directory_iterator(DumpFolder())) {
        if (file.is_regular_file()) {
          return ReadBitmap(file.path());
        }
      }
      ADD_FAILURE() << "the renderer wrote no frame";
      return Image();
    }

    [[nodiscard]] static Image ReadBitmap(
      const std::filesystem::path& path
    )
    {
      std::ifstream file(path, std::ios::binary);
      const std::vector<char> bytes{std::istreambuf_iterator<char>(file), {}};
      BITMAPFILEHEADER header{};
      BITMAPINFOHEADER info{};
      std::memcpy(&header, bytes.data(), sizeof(header));
      std::memcpy(&info, bytes.data() + sizeof(header), sizeof(info));
      EXPECT_EQ(info.biBitCount, 32);
      Image image(Extent{static_cast<int>(info.biWidth), static_cast<int>(std::abs(info.biHeight))});
      for (int y = 0; y < image.size.height; ++y) {
        const int row = info.biHeight < 0 ? y : image.size.height - 1 - y;
        const auto* const pixels = reinterpret_cast<const std::uint8_t*>(bytes.data()) + header.bfOffBits +
          static_cast<std::size_t>(row) * static_cast<std::size_t>(image.size.width) * 4U;
        for (int x = 0; x < image.size.width; ++x) {
          const std::uint8_t* const pixel = pixels + static_cast<std::size_t>(x) * 4U;
          image.At(x, y) = {
            static_cast<double>(pixel[0]), static_cast<double>(pixel[1]), static_cast<double>(pixel[2])
          };
        }
      }
      return image;
    }

    [[nodiscard]] Extent HeadSize() const
    {
      const scfa::gal::OutputContext* const output = mDevice->GetHeadOutputContext(0U);
      const auto* const surface = output->surface->GetContext();
      const auto* const depth = output->depthStencil->GetContext();
      EXPECT_EQ(depth->width_, surface->width_);
      EXPECT_EQ(depth->height_, surface->height_);
      return {static_cast<int>(surface->width_), static_cast<int>(surface->height_)};
    }

    HWND mWindow = nullptr;
    HWND mSecondWindow = nullptr;
    Device* mDevice = nullptr;
    Image mDrawn;
    std::string mWhy;
  };

  INSTANTIATE_TEST_SUITE_P(
    Renderers,
    FitPass,
    ::testing::Values(DeviceApi::Direct3D11, DeviceApi::Direct3D12, DeviceApi::Vulkan),
    [](const ::testing::TestParamInfo<DeviceApi>& api) {
      return api.param == DeviceApi::Vulkan  ? "Vulkan"
        : api.param == DeviceApi::Direct3D11 ? "Direct3D11"
                                             : "Direct3D12";
    }
  );

  /**
   * The same bytes: what the comparison itself loses.
   */
  constexpr double kExact = 1e-6;

  /**
   * The rounding of three steps, and the 1/256 of a pixel a card places its reads with.
   */
  constexpr double kRounding = 3.0;
} // namespace

TEST_P(
  FitPass,
  AnEnlargedPictureIsSharperThanLinearAndGetsNoHalo
)
{
  constexpr Extent kPicture{320, 180};
  constexpr Extent kWindow{480, 270};
  if (!Start(kPicture, kWindow)) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  EXPECT_TRUE(scfa::gal::FitPass::Supported(*mDevice));
  DrawTextLikeStrokes();
  const Image shown = Shown();
  ASSERT_EQ(shown.size, kWindow);
  EXPECT_LE(WorstDifference(shown, FitInto(mDrawn, kWindow, Filter::CatmullRom)), kRounding);

  // Strokes of a letter: rows 20 to 59 of the picture, columns 20 to 77.
  const Image linear = FitInto(mDrawn, kWindow, Filter::Linear);
  const Edges sharp = EdgesInRow(shown, 60, 28, 118);
  const Edges soft = EdgesInRow(linear, 60, 28, 118);
  EXPECT_GT(sharp.steepest, soft.steepest * 1.1);
  EXPECT_GE(sharp.brightest, soft.brightest);

  // No pixel is brighter or darker than the four of the picture around it, or an edge would have a halo.
  double past = 0.0;
  for (int y = 0; y < kWindow.height; ++y) {
    for (int x = 0; x < kWindow.width; ++x) {
      Color color = shown.Near(x, y);
      HoldInRange(
        mDrawn,
        static_cast<int>(std::floor((x + 0.5) / 1.5 - 0.5)),
        static_cast<int>(std::floor((y + 0.5) / 1.5 - 0.5)),
        color,
        &past
      );
    }
  }
  EXPECT_LE(past, 1.0);
}

TEST_P(
  FitPass,
  AnotherShapeStandsBetweenBlackBars
)
{
  if (!Start({256, 192}, {480, 270})) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  const auto expectBars = [this](const Extent window, const Area& expected) {
    const Area area = ScreenSpaces(window, mDrawn.size).PictureArea();
    ASSERT_EQ(area, expected);
    // Twice, as a swap chain has several images: what the last frame left in one is gone too.
    for (const std::uint32_t color : {0xFFFFFFU, 0x4080C0U, 0xFFFFFFU, 0x4080C0U}) {
      FillAll(color);
      const Image shown = Shown();
      EXPECT_LT(WorstDifference(shown, FitInto(mDrawn, window, Filter::Linear)), kExact);
    }
  };
  expectBars({480, 270}, {60, 0, 360, 270});
  Reset({256, 192}, {300, 400});
  expectBars({300, 400}, {0, 87, 300, 225});
  // As wide as the window: its pixels are the picture's.
  Reset({480, 200}, {480, 270});
  FillAll(0);
  Fill({17, 3, 1, 190}, 0x12345F);
  Fill({40, 60, 300, 1}, 0xFEDCBA);
  EXPECT_LT(WorstDifference(Shown(), FitInto(mDrawn, {480, 270}, Filter::Linear)), kExact);
}

TEST_P(
  FitPass,
  APictureThatIsMadeSmallerLosesNoLineWhereverItIs
)
{
  constexpr Extent kPicture{640, 360};
  if (!Start(kPicture, {400, 225})) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  for (const Extent window : {Extent{400, 225}, Extent{160, 90}}) {
    Reset(kPicture, window);
    DrawTextLikeStrokes();
    EXPECT_LE(WorstDifference(Shown(), FitInto(mDrawn, window, Filter::Mean)), kRounding);
    // A line one pixel wide that moves by one pixel each frame is as bright in each of them: it would flicker else.
    const double share = 255.0 * window.width / kPicture.width;
    for (int column = 100; column < 106; ++column) {
      FillAll(0);
      Fill({column, 0, 1, kPicture.height}, 0xFFFFFF);
      const Image shown = Shown();
      double light = 0.0;
      for (int x = 0; x < window.width; ++x) {
        light += shown.Near(x, window.height / 2)[1];
      }
      EXPECT_NEAR(light, share, kRounding) << "line " << column << " in " << window.width;
    }
  }
}

TEST_P(
  FitPass,
  APictureOfTheWindowsSizeIsCopiedExactly
)
{
  constexpr Extent kSize{480, 270};
  if (!Start(kSize, kSize)) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  DrawTextLikeStrokes();
  EXPECT_LT(WorstDifference(Shown(), mDrawn), kExact);
}

TEST_P(
  FitPass,
  EveryResetLeavesThePictureInItsOwnSizeAndTheWindowsImageInTheWindows
)
{
  constexpr Extent kWide{2048, 1080};
  if (!Start({1280, 720}, kWide)) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  std::uint32_t color = 0x204060;
  const auto expectFrames = [&](const Extent picture, const Extent window) {
    const testing::ScopedTrace trace(
      __FILE__,
      __LINE__,
      testing::Message() << picture.width << "x" << picture.height << " in " << window.width << "x" << window.height
    );
    EXPECT_EQ(HeadSize(), picture);
    for (int frame = 0; frame < 2; ++frame) {
      color = (color * 7U + 0x103050U) & 0xFFFFFFU;
      FillAll(color);
      EXPECT_LT(WorstDifference(Shown(), FitInto(mDrawn, window, Filter::Linear)), kExact);
    }
  };
  const auto reset = [&](const Extent picture, const Extent window) {
    Reset(picture, window);
    expectFrames(picture, window);
  };
  expectFrames({1280, 720}, kWide);
  reset({1024, 768}, kWide);
  reset({1920, 1080}, {1920, 1080}); // the window's own: the chain's images are the head's
  reset({1280, 720}, kWide);
  // The swap chain stays, the picture doesn't.
  reset({960, 540}, kWide);
  // The picture stays, the window doesn't: a display that another program switched to a small mode, and back.
  reset({960, 540}, {640, 480});
  reset({960, 540}, kWide);
  // Nothing new asked for (vsync, anti-aliasing): the head keeps its images.
  reset({1280, 720}, kWide);
  const auto* const surface = mDevice->GetHeadOutputContext(0U)->surface.get();
  mDevice->Reset();
  EXPECT_EQ(mDevice->GetHeadOutputContext(0U)->surface.get(), surface);
  expectFrames({1280, 720}, kWide);
}

TEST_P(
  FitPass,
  AWindowGetsAResolutionOfItsOwnAndLosesItAgain
)
{
  constexpr Extent kWindow{480, 270};
  if (!Start(kWindow, kWindow, false)) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  for (const bool fitted : {false, true, false}) {
    const Extent picture = fitted ? Extent{256, 192} : kWindow;
    Reset(picture, kWindow, fitted);
    EXPECT_EQ(HeadSize(), picture);
    EXPECT_EQ(mDevice->GetDeviceContext()->GetHead(0U).mFitted, fitted);
    FillAll(0x4080C0);
    EXPECT_LT(WorstDifference(Shown(), FitInto(mDrawn, kWindow, Filter::Linear)), kExact);
  }
}

TEST_P(
  FitPass,
  AWindowThatChangesItsSizeGetsThePictureBeforeTheNextReset
)
{
  if (!Start({256, 192}, {480, 270})) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  Extent shown{};
  for (const Extent window : {Extent{480, 270}, Extent{600, 200}, Extent{300, 400}}) {
    SizeWindow(window);
    // Vulkan makes its swap chain anew for the window. DXGI stretches the images it has until the Reset.
    for (int frame = 0; frame < 6; ++frame) {
      FillAll(frame % 2 == 0 ? 0xFFFFFFU : 0x4080C0U);
      const Image image = Shown();
      shown = image.size;
      ASSERT_LT(WorstDifference(image, FitInto(mDrawn, shown, Filter::Linear)), kExact);
    }
    EXPECT_EQ(shown, GetParam() == DeviceApi::Vulkan ? window : (Extent{480, 270}));
  }
}

/**
 * Two windows, one of which changes its size again and again while the other keeps its swap chain. An image of that one
 * that each change left behind would be the last to be had after a few of them.
 */
TEST_P(
  FitPass,
  AWindowShowsItsFramesWhileAnotherOneChangesItsSize
)
{
  mSecondWindow = NewWindow();
  ASSERT_NE(mSecondWindow, nullptr);
  // Both are plain windows. A head of another kind that is not fitted takes the whole display from the desktop.
  const auto both = [&](const Extent first, const Extent second) {
    (void)::SetWindowPos(
      mSecondWindow, nullptr, 0, 0, second.width, second.height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE
    );
    DeviceContext context = Context(first, first, false);
    context.AddHead(Head(
      mSecondWindow,
      mSecondWindow,
      false,
      static_cast<std::uint32_t>(second.width),
      static_cast<std::uint32_t>(second.height),
      60U
    ));
    return context;
  };
  constexpr Extent kSize{480, 270};
  for (const bool ownImage : {true, false}) { // Vulkan: whether a window's picture is drawn beside its swap chain
    scfa::gal::gVulkanScaledPresent = ownImage;
    DeviceContext start = both(kSize, kSize);
    try {
      Device::Create(&start);
    } catch (const std::exception& error) {
      GTEST_SKIP() << "no device: " << error.what();
    }
    mDevice = Device::GetInstance();
    for (const bool firstChanges : {false, true}) {
      for (int change = 0; change < 12; ++change) {
        const testing::ScopedTrace trace(
          __FILE__,
          __LINE__,
          testing::Message() << "own image " << ownImage << ", first changes " << firstChanges << ", " << change
        );
        const Extent changed{500 + 4 * change, 280};
        const Extent first = firstChanges ? changed : kSize;
        DeviceContext next = both(first, firstChanges ? kSize : changed);
        mDevice->Reset(&next);
        mDrawn = Image(first);
        for (int frame = 0; frame < change % 3; ++frame) {
          FillAll(0x103050U * static_cast<std::uint32_t>(change + frame + 1) & 0xFFFFFFU);
          ASSERT_LT(WorstDifference(Shown(), mDrawn), kExact);
        }
      }
    }
    Device::DestroyInstance();
  }
}

TEST_P(
  FitPass,
  AMinimizedWindowGetsThePictureWhenItIsBack
)
{
  constexpr Extent kWindow{480, 270};
  if (!Start({256, 192}, kWindow)) {
    GTEST_SKIP() << "no device: " << mWhy;
  }
  for (const bool minimized : {true, false, true, false}) {
    (void)::ShowWindow(mWindow, minimized ? SW_SHOWMINNOACTIVE : SW_SHOWNOACTIVATE);
    ASSERT_EQ(::IsIconic(mWindow) != FALSE, minimized);
    for (int frame = 0; frame < 4; ++frame) {
      FillAll(frame % 2 == 0 ? 0xFFFFFFU : 0x4080C0U);
      if (minimized || frame == 0) { // Vulkan acquires an image for the frame after this one
        mDevice->Present();
        EXPECT_EQ(mDevice->TestCooperativeLevel(), 0);
      } else {
        EXPECT_LT(WorstDifference(Shown(), FitInto(mDrawn, kWindow, Filter::Linear)), kExact);
      }
    }
  }
}
