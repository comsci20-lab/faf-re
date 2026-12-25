// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/ScrWatch.h"

#include <new>
#include <sstream>

namespace moho
{
  namespace
  {
    [[nodiscard]] int GetLuaTypeTag(
      const LuaPlus::LuaObject& valueObject
    ) noexcept
    {
      return valueObject.m_object.tt;
    }

    [[nodiscard]] const char* GetLuaTypeName(
      const int typeTag
    ) noexcept
    {
      switch (typeTag) {
      case LUA_TNIL:
        return "nil";
      case LUA_TBOOLEAN:
        return "boolean";
      case LUA_TLIGHTUSERDATA:
        return "lightuserdata";
      case LUA_TNUMBER:
        return "number";
      case LUA_TSTRING:
        return "string";
      case LUA_TTABLE:
        return "table";
      case LUA_CFUNCTION:
      case LUA_TFUNCTION:
        return "function";
      case LUA_TUSERDATA:
        return "userdata";
      case LUA_TTHREAD:
        return "thread";
      case LUA_TPROTO:
        return "proto";
      case LUA_TUPVALUE:
        return "upvalue";
      default:
        return "<unknown>";
      }
    }

  } // namespace

  /**
   * Initializes one watch entry with empty name and default Lua object payload.
   */
  ScrWatch::ScrWatch()
    : name()
    , obj()
  {}

  /**
   * Initializes one watch entry from copied display-name and Lua object lanes.
   */
  ScrWatch::ScrWatch(
    const fa::string& watchName,
    const LuaPlus::LuaObject& valueObject
  )
    : name()
    , obj(valueObject)
  {
    name.assign(watchName, 0U, fa::string::npos);
  }

  /**
   * Rebinds one watch object to copied name and Lua value lanes.
   */
  ScrWatch& ScrWatch::operator=(
    const ScrWatch& other
  )
  {
    if (this == &other) {
      return *this;
    }

    name.assign(other.name, 0U, fa::string::npos);
    obj = other.obj;
    return *this;
  }

  ScrWatch::~ScrWatch() = default;

  /**
   * Returns one printable Lua type-name lane for this watch value object.
   */
  fa::string ScrWatch::GetType() const
  {
    fa::string typeName{};
    typeName.assign_owned(GetLuaTypeName(GetLuaTypeTag(obj)));
    return typeName;
  }

  /**
   * Formats one printable Lua value lane for this watch entry.
   */
  fa::string ScrWatch::GetValue() const
  {
    fa::string valueText{};

    switch (GetLuaTypeTag(obj)) {
    case LUA_TBOOLEAN:
      valueText.assign_owned(obj.GetBoolean() ? "true" : "false");
      break;

    case LUA_TNUMBER: {
      std::ostringstream numberStream{};
      numberStream << static_cast<float>(obj.GetNumber());
      const std::string formattedNumber = numberStream.str();
      valueText.assign_owned(formattedNumber);
      break;
    }

    case LUA_TSTRING:
      valueText.assign_owned(obj.GetString());
      break;

    case LUA_TNIL:
    case LUA_TLIGHTUSERDATA:
    case LUA_TTABLE:
    case LUA_CFUNCTION:
    case LUA_TFUNCTION:
      valueText.clear();
      break;

    default:
      valueText.assign_owned("<unknown>");
      break;
    }

    return valueText;
  }
} // namespace moho
