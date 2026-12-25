// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

/**
 * MSVC8-era `std::remove` / `std::remove_if`, from the Forged Alliance binary.
 *
 * Everything before the first match is left untouched rather than self-assigned
 * -- a find pass and a shift pass -- and why the shift pass is entered with
 * `first` already pointing at the hole.
 */

#include <cstddef>

namespace fa
{
  /**
   * Shifts every element of `(first, last)` that does not equal `value` down over the hole at `first`, and returns the
   * new logical end.
   */
  template <class ForwardIt, class T>
  ForwardIt remove_shift(
    ForwardIt hole,
    ForwardIt first,
    ForwardIt last,
    const T& value
  )
  {
    for (; first != last; ++first) {
      if (!(*first == value)) {
        *hole = *first;
        ++hole;
      }
    }
    return hole;
  }

  /**
   * from `RCamManager::ForgetCamera`, which is the erase-remove idiom over that vector; formerly
   * `RemoveCameraPointerFromRange` in moho/render/RCamManager.cpp Finds the first element equal to `value`.
   */
  template <class ForwardIt, class T>
  ForwardIt remove(
    ForwardIt first,
    ForwardIt last,
    const T& value
  )
  {
    for (; first != last; ++first) {
      if (*first == value) {
        break;
      }
    }

    if (first == last) {
      return first;
    }

    ForwardIt next = first;
    ++next;
    return remove_shift(first, next, last, value);
  }

  /**
   * Shifts every element of `(first, last)` that fails `pred` down over the
   * hole at `first`, and returns the new logical end.
   */
  template <class ForwardIt, class Pred>
  ForwardIt remove_if_shift(
    ForwardIt hole,
    ForwardIt first,
    ForwardIt last,
    Pred pred
  )
  {
    for (; first != last; ++first) {
      if (!pred(*first)) {
        *hole = *first;
        ++hole;
      }
    }
    return hole;
  }

  /**
   * The predicate form: same two-pass shape as `remove` above.
   */
  template <class ForwardIt, class Pred>
  ForwardIt remove_if(
    ForwardIt first,
    ForwardIt last,
    Pred pred
  )
  {
    for (; first != last; ++first) {
      if (pred(*first)) {
        break;
      }
    }

    if (first == last) {
      return first;
    }

    ForwardIt next = first;
    ++next;
    return remove_if_shift(first, next, last, pred);
  }
} // namespace fa
