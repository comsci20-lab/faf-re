// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (in-game launcher, WP5): the UI Lua's way to the pictures moho/ui/UiArt.h
// draws. Each call draws once per distinct request, keeps the PNG in memory under /scfa-mem/ and returns that path
// for Bitmap:SetTexture.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <cstdio>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/render/UiBackdrop.h"
#include "moho/render/font/MsdfTextGpuRenderer.h"
#include "moho/render/textures/BatchTextureStats.h"
#include "moho/ui/UiPrivate.h"
#include "moho/ui/UiShape.h"
#include "moho/ui/UiArt.h"
#include "moho/ui/UiVecLuaPictures.h"
#include "moho/ui/UiVecRaster.h"
#include "moho/ui/UiVecSvg.h"
#include "scfa/gal/RenderProfiler.h"
#include "scfa/gal/backends/common/ImageCodec.h"

extern "C" const LuaPlus::TObject* luaH_getnum(Table* t, int key);

namespace
{
  using namespace moho::uiart;

  /** FNV-1a over the request, as the picture's name: the same request finds the same picture. */
  std::string NameFor(
    const std::string_view kind,
    const std::string_view request
  )
  {
    std::uint64_t hash = 1469598103934665603ULL;
    for (const char c : request) {
      hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    }
    char text[24];
    std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(hash));
    return std::string(kMemoryPrefix) + std::string(kind) + "/" + text + ".png";
  }

  const char* StringArg(
    lua_State* const L,
    const int index
  )
  {
    return lua_isstring(L, index) ? lua_tostring(L, index) : nullptr;
  }

  double NumberArg(
    lua_State* const L,
    const int index,
    const double fallback
  )
  {
    return lua_isnumber(L, index) ? static_cast<double>(lua_tonumber(L, index)) : fallback;
  }

  Rgba ColorArg(
    lua_State* const L,
    const int index,
    const Rgba fallback
  )
  {
    Rgba color = fallback;
    if (const char* const text = StringArg(L, index)) {
      (void)ParseColor(text, color);
    }
    return color;
  }

  int PushPicture(
    lua_State* const L,
    const std::string& path,
    const auto& draw
  )
  {
    if (FindImage(path) == nullptr) {
      const std::int64_t start = scfa::gal::RenderProfiler::NowTicks();
      const auto image = draw();
      moho::batch_texture_stats::OnPicture(scfa::gal::RenderProfiler::NowTicks() - start, false);
      if (!image) {
        lua_pushnil(L);
        lua_pushstring(L, image.error().c_str());
        return 2;
      }
      RegisterImage(path, EncodePng(*image));
      RegisterPixels(path, *image);
    }
    lua_pushstring(L, path.c_str());
    return 1;
  }

  /** string|nil, why = ScfaUi_Icon(svgElements, sizePixels, color[, strokeWidth=2[, viewBox=24]]) */
  int IconBody(
    lua_State* const L
  )
  {
    const char* const svg = StringArg(L, 1);
    const int size = static_cast<int>(NumberArg(L, 2, 0));
    const char* const colorText = StringArg(L, 3);
    const double stroke = NumberArg(L, 4, 2.0);
    const double viewBox = NumberArg(L, 5, 24.0);
    if (svg == nullptr || size <= 0) {
      lua_pushnil(L);
      lua_pushstring(L, "ScfaUi_Icon(svgElements, sizePixels, color[, strokeWidth[, viewBox]])");
      return 2;
    }
    const Rgba color = ColorArg(L, 3, Rgba{});
    char spec[96];
    std::snprintf(spec, sizeof(spec), "|%d|%s|%g|%g", size, colorText != nullptr ? colorText : "", stroke, viewBox);
    return PushPicture(L, NameFor("icon", std::string(svg) + spec), [&] {
      return DrawIcon(svg, size, color, static_cast<float>(stroke), static_cast<float>(viewBox));
    });
  }

  /** string = ScfaUi_Corner(corner 0-3, radiusPixels, fill[, border[, borderWidth=0]]) */
  int CornerBody(
    lua_State* const L
  )
  {
    const int corner = static_cast<int>(NumberArg(L, 1, 0)) & 3;
    const int radius = std::max(1, static_cast<int>(NumberArg(L, 2, 1)));
    const Rgba fill = ColorArg(L, 3, Rgba{0, 0, 0, 0});
    const Rgba border = ColorArg(L, 4, Rgba{0, 0, 0, 0});
    const double width = NumberArg(L, 5, 0.0);
    char spec[128];
    std::snprintf(
      spec,
      sizeof(spec),
      "%d|%d|%02x%02x%02x%02x|%02x%02x%02x%02x|%g",
      corner,
      radius,
      fill.a,
      fill.r,
      fill.g,
      fill.b,
      border.a,
      border.r,
      border.g,
      border.b,
      width
    );
    return PushPicture(L, NameFor("corner", spec), [&] {
      return std::expected<Image, std::string>(DrawCorner(corner, radius, fill, border, static_cast<float>(width)));
    });
  }

  /** string = ScfaUi_Box(widthPixels, heightPixels, radiusPixels, fill[, border[, borderWidth=0]]) */
  int BoxBody(
    lua_State* const L
  )
  {
    const int width = std::clamp(static_cast<int>(NumberArg(L, 1, 1)), 1, 4096);
    const int height = std::clamp(static_cast<int>(NumberArg(L, 2, 1)), 1, 4096);
    const double radius = NumberArg(L, 3, 0.0);
    const Rgba fill = ColorArg(L, 4, Rgba{0, 0, 0, 0});
    const Rgba border = ColorArg(L, 5, Rgba{0, 0, 0, 0});
    const double borderWidth = NumberArg(L, 6, 0.0);
    char spec[160];
    std::snprintf(
      spec,
      sizeof(spec),
      "%d|%d|%g|%02x%02x%02x%02x|%02x%02x%02x%02x|%g",
      width,
      height,
      radius,
      fill.a,
      fill.r,
      fill.g,
      fill.b,
      border.a,
      border.r,
      border.g,
      border.b,
      borderWidth
    );
    return PushPicture(L, NameFor("box", spec), [&] {
      return std::expected<Image, std::string>(
        DrawRoundedRect(width, height, static_cast<float>(radius), fill, border, static_cast<float>(borderWidth))
      );
    });
  }

  /** The string or number under `key` of the table at the stack's top, pushed nowhere. */
  std::string FieldText(
    lua_State* const L,
    const char* const key
  )
  {
    lua_pushstring(L, key);
    lua_rawget(L, -2);
    std::string text = lua_isstring(L, -1) ? lua_tostring(L, -1) : "";
    lua_pop(L, 1);
    return text;
  }

  double FieldNumber(
    lua_State* const L,
    const char* const key,
    const double fallback
  )
  {
    lua_pushstring(L, key);
    lua_rawget(L, -2);
    const double value = lua_isnumber(L, -1) ? static_cast<double>(lua_tonumber(L, -1)) : fallback;
    lua_pop(L, 1);
    return value;
  }

  // The text of a file in the mounted folders and archives (/scfa/...), or nothing when there is no such file.
  std::optional<std::string> ReadMountedText(
    const std::string& path
  )
  {
    moho::FILE_EnsureWaitHandleSet();
    moho::FWaitHandleSet* const waitHandleSet = moho::FILE_GetWaitHandleSet();
    if (waitHandleSet == nullptr || waitHandleSet->mHandle == nullptr) {
      return std::nullopt;
    }
    fa::string mountedPath{};
    moho::SDiskFileInfo info{};
    (void)waitHandleSet->mHandle->FindFile(&mountedPath, path.c_str(), &info);
    if (mountedPath.empty()) {
      return std::nullopt;
    }
    const scfa::MemBuffer<char> bytes = moho::DISK_ReadFile(mountedPath.c_str());
    if (bytes.mBegin == nullptr) {
      return std::nullopt;
    }
    return std::string(bytes.mBegin, bytes.mEnd);
  }

  // A game texture (a mounted path) as a PNG data URL, decoded once; empty when it can't be read.
  std::string TextureDataUrl(
    const std::string& path
  )
  {
    static std::mutex lock;
    static std::map<std::string, std::string> urls;
    {
      const std::lock_guard guard(lock);
      if (const auto found = urls.find(path); found != urls.end()) {
        return found->second;
      }
    }
    std::string url;
    if (const std::optional<std::string> bytes = ReadMountedText(path)) {
      scfa::gal::imaging::DecodeOptions options{};
      options.format = DXGI_FORMAT_R8G8B8A8_UNORM;
      options.mipLevels = 1;
      options.filter = scfa::gal::imaging::ResizeFilter::None;
      scfa::gal::imaging::Image decoded;
      scfa::gal::imaging::ImageCodec* const codec = scfa::gal::imaging::ImageCodec::Instance();
      if (
        codec != nullptr && SUCCEEDED(codec->Decode(bytes->data(), bytes->size(), options, decoded)) &&
        !decoded.subresources.empty() && decoded.format == DXGI_FORMAT_R8G8B8A8_UNORM
      ) {
        const auto& level = decoded.subresources.front();
        Image image;
        image.width = static_cast<int>(level.width);
        image.height = static_cast<int>(level.height);
        image.rgba.resize(static_cast<std::size_t>(image.width) * image.height * 4);
        for (int y = 0; y < image.height; ++y) {
          std::copy_n(
            decoded.bytes.data() + level.offset + static_cast<std::size_t>(y) * level.rowPitch,
            static_cast<std::size_t>(image.width) * 4,
            image.rgba.data() + static_cast<std::size_t>(y) * image.width * 4
          );
        }
        url = PngDataUrl(image);
      }
    }
    const std::lock_guard guard(lock);
    urls[path] = url;
    return url;
  }

  // `document` with each href that names a mounted file (href="/textures/...") swapped for the picture's data URL, so
  // an SVG layer can mask and colour the game's own textures (a faction's sign in a player's colour).
  std::string LinkTextures(
    std::string document
  )
  {
    static constexpr std::string_view kHref = "href=\"/";
    for (std::size_t at = document.find(kHref); at != std::string::npos; at = document.find(kHref, at)) {
      const std::size_t begin = at + kHref.size() - 1;
      const std::size_t end = document.find('"', begin);
      if (end == std::string::npos) {
        break;
      }
      const std::string url = TextureDataUrl(document.substr(begin, end - begin));
      if (url.empty()) {
        at = end;
        continue;
      }
      document.replace(begin, end - begin, url);
      at = begin + url.size();
    }
    return document;
  }

  /** Added in our engine implementation: `layers` as one vector picture in the texture's pixels, its view box the
   *  part inside the texture's 1-pixel border; nothing when a layer isn't SVG the vector format holds. */
  std::optional<moho::UiVecCompiled> CompileLayers(
    const int width,
    const int height,
    const std::vector<SvgLayer>& layers
  )
  {
    if (width < 4 || height < 4) {
      return std::nullopt;
    }
    moho::UiVecCompiled out;
    out.viewBox[0] = 1.0;
    out.viewBox[1] = 1.0;
    out.viewBox[2] = width - 2.0;
    out.viewBox[3] = height - 2.0;
    std::uint32_t groups = 0u;
    std::uint32_t clips = 0u;
    for (const SvgLayer& layer : layers) {
      // each document stretched over the picture inside its inset, as DrawSvgLayers draws it
      const int inset = std::clamp(layer.inset, 0, std::max(0, std::min(width, height) / 2 - 1));
      const double target[4] = {
        static_cast<double>(inset),
        static_cast<double>(inset),
        static_cast<double>(width - 2 * inset),
        static_cast<double>(height - 2 * inset),
      };
      auto compiled = moho::UiVecCompileSvg(layer.document, "ScfaUi_Svg", moho::kUiVecTolerance, target);
      if (!compiled) {
        return std::nullopt;
      }
      std::uint32_t lastGroup = 0u;
      std::uint32_t lastClip = 0u;
      for (const moho::UiVecCompiledLayer& item : compiled->layers) {
        lastGroup = std::max(lastGroup, item.group & 0xffffu);
        lastClip = std::max(lastClip, item.group >> 16);
      }
      // the layer's opacity applies once to all it draws: one more opacity group, or into the groups it has
      const double opacity = std::clamp(static_cast<double>(layer.opacity), 0.0, 1.0);
      const std::uint32_t own = opacity < 1.0 ? groups + lastGroup + 1u : 0u;
      if (own > 0xffffu || groups + lastGroup > 0xffffu || clips + lastClip > 0xffffu) {
        return std::nullopt;
      }
      const double blur = std::max(0.0, static_cast<double>(layer.blur));
      const auto paintBase = static_cast<std::uint32_t>(out.paints.size());
      for (moho::UiVecCompiledLayer& item : compiled->layers) {
        std::uint32_t group = item.group & 0xffffu;
        std::uint32_t clip = item.group >> 16;
        group = group != 0u ? group + groups : 0u;
        clip = clip != 0u ? clip + clips : 0u;
        if (opacity < 1.0) {
          if (group != 0u) {
            item.groupOpacity *= opacity;
          } else {
            group = own;
            item.groupOpacity = opacity;
          }
        }
        item.group = group | (clip << 16);
        item.paint += paintBase;
        const bool clipOutline =
          item.kind == moho::UiVecLayerKind::ClipNonZero || item.kind == moho::UiVecLayerKind::ClipEvenOdd;
        if (blur > 0.0 && !clipOutline) {
          // the layer's blur adds to its shapes' own (Gaussians add as variances)
          item.blur = std::sqrt(item.blur * item.blur + blur * blur);
          item.bounds[0] -= 3.0 * blur;
          item.bounds[1] -= 3.0 * blur;
          item.bounds[2] += 3.0 * blur;
          item.bounds[3] += 3.0 * blur;
        }
        out.layers.push_back(std::move(item));
      }
      for (moho::UiVecCompiledPaint& paint : compiled->paints) {
        out.paints.push_back(std::move(paint));
      }
      groups += lastGroup + (own != 0u ? 1u : 0u);
      clips += lastClip;
    }
    return out;
  }

  /** string|nil, why = ScfaUi_Svg(widthPixels, heightPixels, layers[, layoutWidth, layoutHeight]): each layer an SVG
   *  document, or a table { svg = document, blur = pixels, opacity = 0..1 }, the first at the bottom. */
  // Added in our engine implementation: `picture` alone in a pack, for the CPU rasterizer; null when it won't pack.
  std::shared_ptr<const moho::UiVecPack> OnePicturePack(
    const moho::UiVecCompiled& picture
  )
  {
    const std::pair<std::string_view, const moho::UiVecCompiled*> one[1] = {{"p", &picture}};
    auto bytes = moho::UiVecBuildPack(std::span<const std::pair<std::string_view, const moho::UiVecCompiled*>>(one));
    if (!bytes) {
      return nullptr;
    }
    auto pack = std::make_shared<moho::UiVecPack>();
    std::string why;
    return pack->Load(std::move(*bytes), why) && pack->Pictures().size() == 1u ? pack : nullptr;
  }

  int SvgBody(
    lua_State* const L
  )
  {
    const int width = static_cast<int>(NumberArg(L, 1, 0));
    const int height = static_cast<int>(NumberArg(L, 2, 0));
    const int layoutWidth = static_cast<int>(NumberArg(L, 4, 0));
    const int layoutHeight = static_cast<int>(NumberArg(L, 5, 0));
    if (
      width <= 0 || height <= 0 || !lua_istable(L, 3) || layoutWidth < 0 || layoutHeight < 0 ||
      (layoutWidth > 0) != (layoutHeight > 0)
    ) {
      lua_pushnil(L);
      lua_pushstring(L, "ScfaUi_Svg(widthPixels, heightPixels, layers[, layoutWidth, layoutHeight])");
      return 2;
    }
    std::vector<SvgLayer> layers;
    std::vector<std::pair<std::size_t, std::string>> files;
    std::string request = std::to_string(width) + "x" + std::to_string(height);
    if (layoutWidth > 0) {
      request += "@" + std::to_string(layoutWidth) + "x" + std::to_string(layoutHeight);
    }
    for (int i = 1;; ++i) {
      lua_rawgeti(L, 3, i);
      if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        break;
      }
      SvgLayer layer;
      if (lua_isstring(L, -1)) {
        layer.document = lua_tostring(L, -1);
      } else if (lua_istable(L, -1)) {
        layer.document = FieldText(L, "svg");
        layer.blur = static_cast<float>(FieldNumber(L, "blur", 0.0));
        layer.opacity = static_cast<float>(FieldNumber(L, "opacity", 1.0));
        layer.inset = static_cast<int>(FieldNumber(L, "inset", 0.0));
        // a document in a mounted file (/scfa/...): its path stands in the request, the text is read once drawn
        if (const std::string file = FieldText(L, "file"); !file.empty()) {
          layer.document.clear();
          request += "|file:" + file;
          files.push_back({layers.size(), file});
        }
      }
      lua_pop(L, 1);
      char spec[64];
      std::snprintf(spec, sizeof(spec), "|%g|%g|%d|", layer.blur, layer.opacity, layer.inset);
      request += spec;
      request += layer.document;
      layers.push_back(std::move(layer));
    }
    const std::string path = NameFor("svg", request);
    std::shared_ptr<const moho::UiVecPack> raster; // the picture compiled, when it is
    // Added in our engine implementation: one design file filling the picture (inset 1, the texture's border) is
    // also in the vector pack under its archive path, which bitmaps draw on the GPU (ren_UiSvgPictures).
    if (
      layers.size() == 1u && files.size() == 1u && layers[0].blur == 0.0f && layers[0].opacity == 1.0f &&
      layers[0].inset == 1
    ) {
      std::string name = files[0].second;
      std::transform(name.begin(), name.end(), name.begin(), [](const unsigned char c) {
        return c == '\\' ? '/' : static_cast<char>(std::tolower(c));
      });
      constexpr std::string_view kMount = "/scfa/";
      if (name.starts_with(kMount)) {
        RegisterVecSource(path, name.substr(kMount.size()));
      }
    } else if (moho::ren_UiSvgPictures && FindVecSource(path).empty()) {
      // Added in our engine implementation: any other picture of SVG the vector format holds is compiled for the GPU
      // too, which draws it in place of the texture (a Lua-made picture, named by its serial)
      std::vector<SvgLayer> documents = layers;
      bool read = true;
      for (const auto& [index, file] : files) {
        std::optional<std::string> text = ReadMountedText(file);
        if (!text) {
          read = false;
          break;
        }
        documents[index].document = std::move(*text);
      }
      if (std::optional<moho::UiVecCompiled> picture = read ? CompileLayers(width, height, documents) : std::nullopt) {
        raster = OnePicturePack(*picture);
        if (const std::uint32_t serial = moho::UI_AddLuaVecPicture(path, std::move(*picture)); serial != 0u) {
          RegisterVecSource(path, "#" + std::to_string(serial));
        }
      }
    }
    // Added in our engine implementation: a picture the GPU draws from its vector form is drawn on the CPU only once
    // its texels are read (a tinted or tiled bitmap, the GPU route off); its files are read and linked now.
    if (moho::ren_UiSvgPictures && !FindVecSource(path).empty()) {
      if (FindImage(path) == nullptr && FindDeferred(path) == nullptr) {
        for (const auto& [index, file] : files) {
          std::optional<std::string> text = ReadMountedText(file);
          if (!text) {
            lua_pushnil(L);
            lua_pushstring(L, ("no such SVG file: " + file).c_str());
            return 2;
          }
          layers[index].document = std::move(*text);
        }
        auto picture = std::make_shared<DeferredPicture>();
        picture->width = width;
        picture->height = height;
        picture->logicalWidth = layoutWidth;
        picture->logicalHeight = layoutHeight;
        if (!raster) {
          if (std::optional<moho::UiVecCompiled> compiled = CompileLayers(width, height, layers)) {
            raster = OnePicturePack(*compiled);
          }
        }
        if (raster) {
          // drawn as the GPU draws it, from the same layers (UiVecRaster.h)
          picture->bytes = raster->Bytes().size();
          picture->draw = [raster, width, height, layoutWidth, layoutHeight]() -> std::expected<Image, std::string> {
            Image image;
            image.width = width;
            image.height = height;
            image.logicalWidth = layoutWidth;
            image.logicalHeight = layoutHeight;
            image.rgba.resize(static_cast<std::size_t>(width) * height * 4u);
            moho::UiVecRasterize(*raster, raster->Pictures()[0], width, height, 0.0f, 0.0f, 1.0f, image.rgba);
            return image;
          };
          RegisterDeferred(path, std::move(picture));
          moho::batch_texture_stats::OnPicture(-1, false);
          lua_pushstring(L, path.c_str());
          return 1;
        }
        for (SvgLayer& layer : layers) {
          layer.document = LinkTextures(std::move(layer.document));
          picture->bytes += layer.document.size();
        }
        picture->draw = [width, height, layoutWidth, layoutHeight, layers = std::move(layers)] {
          auto image = DrawSvgLayers(width, height, layers);
          if (image) {
            image->logicalWidth = layoutWidth;
            image->logicalHeight = layoutHeight;
          }
          return image;
        };
        RegisterDeferred(path, std::move(picture));
        moho::batch_texture_stats::OnPicture(-1, false);
      }
      lua_pushstring(L, path.c_str());
      return 1;
    }
    return PushPicture(L, path, [&]() -> std::expected<Image, std::string> {
      for (const auto& [index, file] : files) {
        std::optional<std::string> text = ReadMountedText(file);
        if (!text) {
          return std::unexpected("no such SVG file: " + file);
        }
        layers[index].document = std::move(*text);
      }
      for (SvgLayer& layer : layers) {
        layer.document = LinkTextures(std::move(layer.document));
      }
      auto image = DrawSvgLayers(width, height, layers);
      if (image) {
        image->logicalWidth = layoutWidth;
        image->logicalHeight = layoutHeight;
      }
      return image;
    });
  }

  /** world = ScfaUi_Backdrop(areas): the glass panels whose world is blurred, each { left, top, right, bottom,
   *  cutTopLeft, cutTopRight, cutBottomRight, cutBottomLeft } in screen pixels; nil or an empty table for none. */
  int BackdropBody(
    lua_State* const L
  )
  {
    std::vector<moho::UiBackdropArea> areas;
    if (lua_istable(L, 1)) {
      for (int i = 1;; ++i) {
        lua_rawgeti(L, 1, i);
        if (!lua_istable(L, -1)) {
          lua_pop(L, 1);
          break;
        }
        float values[8] = {};
        for (int k = 0; k < 8; ++k) {
          lua_rawgeti(L, -1, k + 1);
          values[k] = lua_isnumber(L, -1) ? static_cast<float>(lua_tonumber(L, -1)) : 0.0f;
          lua_pop(L, 1);
        }
        lua_pop(L, 1);
        moho::UiBackdropArea area;
        area.left = values[0];
        area.top = values[1];
        area.right = values[2];
        area.bottom = values[3];
        for (int k = 0; k < 4; ++k) {
          area.cut[k] = values[4 + k];
        }
        areas.push_back(area);
      }
    }
    moho::UI_SetBackdropAreas(std::move(areas));
    // Added in our engine implementation: whether the last frame drew a world behind the interface; without one the
    // caller can stop reporting its glass until a world comes back.
    lua_pushboolean(L, moho::UI_WorldDrawn() ? 1 : 0);
    return 1;
  }

  /**
   * One layout value as Lua's `control.Left()` reads it: the number the lazy var holds, else the lazy var called,
   * which works it out and keeps it as Lua does. False when that fails; nothing is stored then.
   */
  bool ReadLayoutValue(
    LuaPlus::LuaState* const state,
    const moho::CScriptLazyVar_float& value,
    lua_Number& out
  )
  {
    const LuaPlus::LuaObject& object = value;
    if (object.m_state == nullptr) {
      return false;
    }
    if (object.m_object.tt == LUA_TTABLE) {
      const LuaPlus::TObject* const slot = luaH_getnum(static_cast<Table*>(object.m_object.value.p), 1);
      if (slot->tt == LUA_TNUMBER) {
        out = slot->value.n;
        return true;
      }
    }
    lua_State* const L = state->m_state;
    const int top = lua_gettop(L);
    object.PushStack(state);
    const bool ok = LuaCallProtected(L, 0, 1) == 0 && lua_isnumber(L, -1);
    if (ok) {
      out = lua_tonumber(L, -1);
    }
    lua_settop(L, top);
    return ok;
  }

  /**
   * changed, shown, gone = ScfaUi_Edges(controls, out[, ownerKey, owner]): for each control of the list that shows
   * (alpha over 0.01, no hidden control above it) and whose layout reads, seven entries in `out` from the start:
   * control, left, top, right, bottom, depth, alpha. `changed` says whether any differ from what `out` held; `gone`
   * counts controls destroyed or (with ownerKey) whose field ownerKey is no longer `owner`. Added in our engine
   * implementation: what Lua read control by control each frame, in one call.
   */
  int EdgesBody(
    lua_State* const L
  )
  {
    if (!lua_istable(L, 1) || !lua_istable(L, 2)) {
      luaL_error(L, "ScfaUi_Edges(controls, out[, ownerKey, owner]) takes two tables");
    }
    const bool owned = lua_gettop(L) >= 4 && lua_isstring(L, 3);
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(L);
    const int count = lua_getn(L, 1);
    int shown = 0;
    int gone = 0;
    bool changed = false;
    // writes out[at] and notes whether it held something else
    const auto Put = [&](const int at, const auto push) {
      lua_rawgeti(L, 2, at);
      push();
      if (!lua_rawequal(L, -1, -2)) {
        changed = true;
        lua_rawseti(L, 2, at);
        lua_pop(L, 1);
      } else {
        lua_pop(L, 2);
      }
    };
    for (int i = 1; i <= count; ++i) {
      lua_rawgeti(L, 1, i);
      const int item = lua_gettop(L);
      if (!lua_istable(L, item)) {
        lua_pop(L, 1);
        continue;
      }
      LuaPlus::LuaObject object(LuaPlus::LuaStackObject(state, item));
      moho::CScriptObject** const slot = moho::SCR_ScriptObjectSlot(object);
      bool alive = slot != nullptr && *slot != nullptr;
      if (alive && owned) {
        lua_pushvalue(L, 3);
        lua_rawget(L, item);
        alive = lua_rawequal(L, -1, 4) != 0;
        lua_pop(L, 1);
      }
      if (!alive) {
        ++gone;
        lua_pop(L, 1);
        continue;
      }
      moho::CMauiControl* const control = moho::SCR_FromLua_CMauiControl(object, state);
      bool hidden = false;
      for (moho::CMauiControl* at = control; at != nullptr; at = at->GetParent()) {
        if (at->IsHidden()) {
          hidden = true;
          break;
        }
      }
      lua_Number edges[5] = {};
      const bool laid = !hidden && ReadLayoutValue(state, control->mLeftLV, edges[0]) &&
        ReadLayoutValue(state, control->mTopLV, edges[1]) && ReadLayoutValue(state, control->mRightLV, edges[2]) &&
        ReadLayoutValue(state, control->mBottomLV, edges[3]) && ReadLayoutValue(state, control->mDepthLV, edges[4]);
      const lua_Number alpha = laid ? static_cast<lua_Number>(control->GetAlpha()) : 0;
      if (alpha > static_cast<lua_Number>(0.01)) {
        const int at = shown * 7;
        ++shown;
        Put(at + 1, [&] {
          lua_pushvalue(L, item);
        });
        for (int k = 0; k < 5; ++k) {
          Put(at + 2 + k, [&] {
            lua_pushnumber(L, edges[k]);
          });
        }
        Put(at + 7, [&] {
          lua_pushnumber(L, alpha);
        });
      }
      lua_pop(L, 1);
    }
    lua_pushboolean(L, changed ? 1 : 0);
    lua_pushnumber(L, static_cast<lua_Number>(shown));
    lua_pushnumber(L, static_cast<lua_Number>(gone));
    return 3;
  }

  /** bool = ScfaUi_ShapesActive(): Bitmap:SetShapes layers are drawn by the GPU on this renderer. */
  int ShapesActiveBody(
    lua_State* const L
  )
  {
    lua_pushboolean(L, moho::MsdfTextGpuRenderer::Get().IsActive() ? 1 : 0);
    return 1;
  }

  /** ScfaUi_ShapeScale([scale]) -> scale: screen pixels per design unit for every Bitmap:SetShapes layer. */
  int ShapeScaleBody(
    lua_State* const L
  )
  {
    if (lua_isnumber(L, 1)) {
      moho::UiShapeSetGlobalScale(static_cast<float>(lua_tonumber(L, 1)));
    }
    lua_pushnumber(L, moho::UiShapeGlobalScale());
    return 1;
  }

  template <int (*Body)(lua_State*)>
  int Binding(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    return state != nullptr && state->m_state != nullptr ? Body(state->m_state) : 0;
  }

  void RegisterUiArtBindings()
  {
    using moho::CScrLuaBinder;
    static CScrLuaBinder icon(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Icon",
      &Binding<&IconBody>,
      nullptr,
      "<global>",
      "string ScfaUi_Icon(svgElements, sizePixels, color, [strokeWidth], [viewBox]) - an icon drawn from SVG elements, "
      "as a texture path."
    );
    static CScrLuaBinder corner(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Corner",
      &Binding<&CornerBody>,
      nullptr,
      "<global>",
      "string ScfaUi_Corner(corner, radiusPixels, fill, [border], [borderWidth]) - one rounded corner (0 top left, "
      "clockwise), as a texture path."
    );
    static CScrLuaBinder svg(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Svg",
      &Binding<&SvgBody>,
      nullptr,
      "<global>",
      "string ScfaUi_Svg(widthPixels, heightPixels, layers) - SVG documents drawn at that size, each blurred and faded "
      "on its own and laid over each other, as a texture path."
    );
    static CScrLuaBinder box(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Box",
      &Binding<&BoxBody>,
      nullptr,
      "<global>",
      "string ScfaUi_Box(widthPixels, heightPixels, radiusPixels, fill, [border], [borderWidth]) - a rounded box, as a "
      "texture path."
    );
    static CScrLuaBinder edges(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Edges",
      &Binding<&EdgesBody>,
      nullptr,
      "<global>",
      "changed, shown, gone = ScfaUi_Edges(controls, out[, ownerKey, owner]) - for each shown control whose layout "
      "reads, seven entries in out (control, left, top, right, bottom, depth, alpha); changed when out held other "
      "values; gone counts destroyed controls and, with ownerKey, those whose field ownerKey is no longer owner."
    );
    static CScrLuaBinder shapesActive(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_ShapesActive",
      &Binding<&ShapesActiveBody>,
      nullptr,
      "<global>",
      "bool ScfaUi_ShapesActive() - whether Bitmap:SetShapes layers are drawn on this renderer; without it a bitmap "
      "draws its texture instead."
    );
    static CScrLuaBinder shapeScale(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_ShapeScale",
      &Binding<&ShapeScaleBody>,
      nullptr,
      "<global>",
      "number ScfaUi_ShapeScale([scale]) - screen pixels per design unit for every Bitmap:SetShapes layer (the "
      "interface's scale), set when given."
    );
    static CScrLuaBinder backdrop(
      moho::SCR_UserLuaInitSet(),
      "ScfaUi_Backdrop",
      &Binding<&BackdropBody>,
      nullptr,
      "<global>",
      "ScfaUi_Backdrop(areas) - the glass panels whose world is drawn blurred, each { left, top, right, bottom, "
      "cutTopLeft, cutTopRight, cutBottomRight, cutBottomLeft } in screen pixels; returns whether the last frame drew "
      "a "
      "world behind the interface."
    );
  }

  struct UiArtLuaFuncDefBootstrap
  {
    UiArtLuaFuncDefBootstrap()
    {
      RegisterUiArtBindings();
    }
  };

  UiArtLuaFuncDefBootstrap gUiArtLuaFuncDefBootstrap;
} // namespace
