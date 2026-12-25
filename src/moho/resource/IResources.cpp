// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "IResources.h"

namespace
{
  [[nodiscard]] fa::string* ResourceDepositTypeNameTable() noexcept
  {
    static fa::string sResourceDepositTypeNames[3] = {
      fa::string(""),
      fa::string("Mass"),
      fa::string("Hydrocarbon"),
    };

    return sResourceDepositTypeNames;
  }
} // namespace

namespace moho
{
  scfa::RType* IResources::sType = nullptr;

  /**
   * Initializes the IResources base-subobject vtable slot.
   */
  IResources::IResources() noexcept = default;

  /**
   * Tears down the IResources base-subobject vtable state.
   */
  IResources::~IResources() noexcept = default;

  /**
   * Walks one `[begin,end)` string array and returns the first exact match for
   * `value`; otherwise returns `end`.
   */
  fa::string* SearchStringArrayFor(
    fa::string* const begin,
    fa::string* const end,
    const fa::string* const value
  )
  {
    fa::string* cursor = begin;
    while (cursor != end) {
      if (cursor->compare(value->view()) == 0) {
        break;
      }
      ++cursor;
    }
    return cursor;
  }

  /**
   * Finds one deposit type enum by searching the static type-name table and
   * returns `kNone` when the text is unknown.
   */
  EDepositType IResources::Translate(
    const fa::string& depositTypeName
  )
  {
    fa::string* const begin = ResourceDepositTypeNameTable();
    fa::string* const end = begin + 3;
    fa::string* const found = SearchStringArrayFor(begin, end, &depositTypeName);
    if (found == end) {
      return kNone;
    }

    return static_cast<EDepositType>(found - begin);
  }

  /**
   * Resolves one deposit-type enum lane back to its string table entry.
   */
  const fa::string* IResources::Translate(
    const EDepositType depositType
  )
  {
    fa::string* const begin = ResourceDepositTypeNameTable();
    return begin + static_cast<int>(depositType);
  }
} // namespace moho
