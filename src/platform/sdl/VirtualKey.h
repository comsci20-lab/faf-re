// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <SDL3/SDL_keyboard.h>

#include <Windows.h>

namespace platform::window::sdl
{
  /**
   * @brief Translate an SDL layout keycode to the Windows virtual key the engine consumes.
   * @return The Windows virtual-key code, or zero if the SDL key has no mapping.
   */
  [[nodiscard]] static inline int VirtualKeyOf(
    const SDL_Keycode key
  )
  {
    if (key >= SDLK_A && key <= SDLK_Z) {
      return 'A' + static_cast<int>(key - SDLK_A);
    }
    if (key >= SDLK_0 && key <= SDLK_9) {
      return '0' + static_cast<int>(key - SDLK_0);
    }
    if (key >= SDLK_F1 && key <= SDLK_F12) {
      return VK_F1 + static_cast<int>(key - SDLK_F1);
    }
    if (key >= SDLK_F13 && key <= SDLK_F24) {
      return VK_F13 + static_cast<int>(key - SDLK_F13);
    }
    switch (key) {
    case SDLK_BACKSPACE:
      return VK_BACK;
    case SDLK_TAB:
      return VK_TAB;
    case SDLK_CLEAR:
      return VK_CLEAR;
    case SDLK_RETURN:
      return VK_RETURN;
    case SDLK_PAUSE:
      return VK_PAUSE;
    case SDLK_CAPSLOCK:
      return VK_CAPITAL;
    case SDLK_ESCAPE:
      return VK_ESCAPE;
    case SDLK_SPACE:
      return VK_SPACE;
    case SDLK_PAGEUP:
      return VK_PRIOR;
    case SDLK_PAGEDOWN:
      return VK_NEXT;
    case SDLK_END:
      return VK_END;
    case SDLK_HOME:
      return VK_HOME;
    case SDLK_LEFT:
      return VK_LEFT;
    case SDLK_UP:
      return VK_UP;
    case SDLK_RIGHT:
      return VK_RIGHT;
    case SDLK_DOWN:
      return VK_DOWN;
    case SDLK_SELECT:
      return VK_SELECT;
    case SDLK_EXECUTE:
      return VK_EXECUTE;
    case SDLK_PRINTSCREEN:
      return VK_SNAPSHOT;
    case SDLK_INSERT:
      return VK_INSERT;
    case SDLK_DELETE:
      return VK_DELETE;
    case SDLK_HELP:
      return VK_HELP;
    case SDLK_LGUI:
      return VK_LWIN;
    case SDLK_RGUI:
      return VK_RWIN;
    case SDLK_APPLICATION:
      return VK_APPS;
    case SDLK_KP_0:
      return VK_NUMPAD0;
    case SDLK_KP_1:
      return VK_NUMPAD1;
    case SDLK_KP_2:
      return VK_NUMPAD2;
    case SDLK_KP_3:
      return VK_NUMPAD3;
    case SDLK_KP_4:
      return VK_NUMPAD4;
    case SDLK_KP_5:
      return VK_NUMPAD5;
    case SDLK_KP_6:
      return VK_NUMPAD6;
    case SDLK_KP_7:
      return VK_NUMPAD7;
    case SDLK_KP_8:
      return VK_NUMPAD8;
    case SDLK_KP_9:
      return VK_NUMPAD9;
    case SDLK_KP_MULTIPLY:
      return VK_MULTIPLY;
    case SDLK_KP_PLUS:
      return VK_ADD;
    case SDLK_KP_MINUS:
      return VK_SUBTRACT;
    case SDLK_KP_PERIOD:
      return VK_DECIMAL;
    case SDLK_KP_DIVIDE:
      return VK_DIVIDE;
    case SDLK_KP_ENTER:
      return VK_RETURN;
    case SDLK_NUMLOCKCLEAR:
      return VK_NUMLOCK;
    case SDLK_SCROLLLOCK:
      return VK_SCROLL;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT:
      return VK_SHIFT;
    case SDLK_LCTRL:
    case SDLK_RCTRL:
      return VK_CONTROL;
    case SDLK_LALT:
    case SDLK_RALT:
      return VK_MENU;
    case SDLK_SEMICOLON:
      return VK_OEM_1;
    case SDLK_EQUALS:
    case SDLK_PLUS:
      return VK_OEM_PLUS;
    case SDLK_COMMA:
      return VK_OEM_COMMA;
    case SDLK_MINUS:
      return VK_OEM_MINUS;
    case SDLK_PERIOD:
      return VK_OEM_PERIOD;
    case SDLK_SLASH:
      return VK_OEM_2;
    case SDLK_GRAVE:
      return VK_OEM_3;
    case SDLK_LEFTBRACKET:
      return VK_OEM_4;
    case SDLK_BACKSLASH:
      return VK_OEM_5;
    case SDLK_RIGHTBRACKET:
      return VK_OEM_6;
    case SDLK_APOSTROPHE:
      return VK_OEM_7;
    default:
      return 0;
    }
  }

  /**
   * @brief Resolve a Windows virtual key using SDL's current key-event mapping.
   * @return True with the keycode and first matching scancode in SDL order.
   *         If no scancode matches, both outputs keep their original values.
   */
  [[nodiscard]] static inline bool KeyOfVirtualKey(
    const int virtualKey,
    unsigned int& keycode,
    int& scancode
  )
  {
    for (int code = 0; code < SDL_SCANCODE_COUNT; ++code) {
      const SDL_Keycode key = SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(code), SDL_KMOD_NONE, true);
      if (key != SDLK_UNKNOWN && VirtualKeyOf(key) == virtualKey) {
        keycode = key;
        scancode = code;
        return true;
      }
    }
    return false;
  }
} // namespace platform::window::sdl
