// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa::D3DErrorToString / D3DErrorToWideString: the HRESULT text table (D3DErrorTable.inc). Codes come from the
// SDK headers' macros, so a wrong code value in the table shows as "n/a" here. Unknown codes give "n/a"; the narrow
// and the wide table must agree on every code.

#include <gtest/gtest.h>

#include <windows.h>

#include <d3d9.h>
#include <dxgi.h>

#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "scfa/gal/Error.hpp"

namespace
{
  struct Row
  {
    HRESULT code;
    const char* text;
  };

  const Row kRows[] = {
    {S_OK, "Success (S_OK)"},
    {E_FAIL, "The call failed for an unspecified reason (E_FAIL)"},
    {E_OUTOFMEMORY, "The system is out of memory (E_OUTOFMEMORY)"},
    {E_INVALIDARG, "An argument to the call is not acceptable (E_INVALIDARG)"},
    {E_UNEXPECTED, "An unexpected failure (E_UNEXPECTED)"},
    {REGDB_E_CLASSNOTREG, "The COM class isn't registered on this system"},
    {CO_E_NOTINITIALIZED, "COM hasn't been set up on this thread"},
    {D3DERR_OUTOFVIDEOMEMORY, "The video card is out of memory"},
    {D3DERR_WASSTILLDRAWING, "The GPU is still busy with this resource"},
    {D3DERR_WRONGTEXTUREFORMAT, "This texture format can't be used here"},
    {D3DERR_DRIVERINTERNALERROR, "The display driver hit an internal fault"},
    {D3DERR_DEVICELOST, "The device was lost and must be reset"},
    {D3DERR_DEVICENOTRESET, "The device was lost but can be reset now"},
    {D3DERR_INVALIDCALL, "A Direct3D call got bad arguments or came at the wrong time"},
    {D3DERR_NOTAVAILABLE, "The device doesn't offer the queried feature"},
    {DXGI_ERROR_INVALID_CALL, "DXGI: the call's arguments or timing are wrong"},
    {DXGI_ERROR_UNSUPPORTED, "DXGI: the feature isn't supported here"},
    {DXGI_ERROR_DEVICE_REMOVED, "DXGI: the video card was removed or its driver restarted"},
    {DXGI_ERROR_DEVICE_HUNG, "DXGI: the video card stopped responding"},
    {DXGI_ERROR_DEVICE_RESET, "DXGI: the device was reset by a faulty command"},
    {DXGI_ERROR_WAS_STILL_DRAWING, "DXGI: the GPU is still busy with this resource"},
    {DXGI_STATUS_OCCLUDED, "DXGI: the window is hidden, so nothing was shown"},
  };

  std::wstring Widen(
    const char* const text
  )
  {
    std::wstring wide;
    for (const char* c = text; *c != '\0'; ++c) {
      wide.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*c)));
    }
    return wide;
  }
} // namespace

TEST(
  GalD3DErrors,
  KnownCodesGiveTheirText
)
{
  for (const Row& row : kRows) {
    const long code = static_cast<long>(row.code);
    EXPECT_STREQ(scfa::D3DErrorToString(code), row.text) << std::hex << static_cast<unsigned long>(code);
    EXPECT_EQ(std::wstring(scfa::D3DErrorToWideString(code)), Widen(row.text))
      << std::hex << static_cast<unsigned long>(code);
  }
}

TEST(
  GalD3DErrors,
  UnknownCodesAreNotAvailable
)
{
  for (const std::uint32_t code : {0x12340001U, 0x80FF0001U, 0xFFFFFFFFU, 0x7FFFFFFFU, 0x88760096U}) {
    EXPECT_STREQ(scfa::D3DErrorToString(static_cast<long>(code)), "n/a") << std::hex << code;
    EXPECT_STREQ(scfa::D3DErrorToWideString(static_cast<long>(code)), L"n/a") << std::hex << code;
  }
}

TEST(
  GalD3DErrors,
  NarrowAndWideTablesAgreeOnEveryCode
)
{
  // Every facility (high 16 bits) the table has a code in, all 65536 codes of each.
  const std::uint32_t facilities[] = {
    0x0000U, 0x0876U, 0x087AU, 0x8000U, 0x8004U, 0x8007U, 0x8876U, 0x8879U, 0x887AU, 0x887CU, 0x887EU
  };
  std::vector<std::uint32_t> mismatches;
  std::size_t known = 0U;
  for (const std::uint32_t facility : facilities) {
    for (std::uint32_t low = 0U; low <= 0xFFFFU; ++low) {
      const long code = static_cast<long>((facility << 16U) | low);
      const char* const narrow = scfa::D3DErrorToString(code);
      const wchar_t* const wide = scfa::D3DErrorToWideString(code);
      std::size_t index = 0U;
      while (narrow[index] != '\0' && static_cast<wchar_t>(static_cast<unsigned char>(narrow[index])) == wide[index]) {
        ++index;
      }
      if (narrow[index] != '\0' || wide[index] != L'\0') {
        mismatches.push_back(static_cast<std::uint32_t>(code));
      }
      if (std::strcmp(narrow, "n/a") != 0) {
        ++known;
      }
    }
  }
  EXPECT_TRUE(mismatches.empty()) << mismatches.size() << " codes differ, the first 0x" << std::hex
                                  << (mismatches.empty() ? 0U : mismatches.front());
  EXPECT_GE(known, std::size(kRows));
}
