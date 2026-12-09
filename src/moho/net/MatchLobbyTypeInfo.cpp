// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/net/MatchLobbyTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/net/MatchLobby.h"
#include "gpg/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Address: 0x00C039C0 (FUN_00C039C0, atexit destructor of the CLobbyTypeInfo object)
   */
  [[nodiscard]] moho::CMatchLobbyTypeInfo& GetCMatchLobbyTypeInfo() noexcept
  {
    static moho::CMatchLobbyTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Address: 0x007CB630 (FUN_007CB630)
   *
   * What it does:
   * Registers `CScriptObject` as one reflected `CMatchLobby` base lane at
   * offset `+0x00`.
   */
  void AddCScriptObjectBaseToCMatchLobbyType(
    gpg::RType* const typeInfo
  )
  {
    gpg::AddReflectedBase<moho::CScriptObject>(typeInfo);
  }

  /**
   * Address: 0x00BDFE30 (FUN_00BDFE30, register_CLobbyTypeInfo)
   *
   * What it does:
   * Constructs the global CMatchLobby type descriptor.
   */
  void register_CMatchLobbyTypeInfo()
  {
    (void)GetCMatchLobbyTypeInfo();
  }

  struct CMatchLobbyTypeInfoRegistration
  {
    CMatchLobbyTypeInfoRegistration()
    {
      register_CMatchLobbyTypeInfo();
    }
  };

  [[maybe_unused]] CMatchLobbyTypeInfoRegistration gCMatchLobbyTypeInfoRegistration;
} // namespace

namespace moho
{
  /**
   * Address: 0x007C0820 (FUN_007C0820, Moho::CLobbyTypeInfo::CLobbyTypeInfo)
   */
  CMatchLobbyTypeInfo::CMatchLobbyTypeInfo()
    : gpg::RType()
  {
    gpg::PreRegisterRType(typeid(CMatchLobby), this);
  }

  /**
   * Address: 0x007C08C0 (FUN_007C08C0, Moho::CLobbyTypeInfo::dtr)
   */
  CMatchLobbyTypeInfo::~CMatchLobbyTypeInfo() = default;

  /**
   * Address: 0x007C08B0 (FUN_007C08B0, Moho::CLobbyTypeInfo::GetName)
   *
   * IDA signature:
   * const char *Moho::CMatchLobbyTypeInfo::GetName();
   */
  const char* CMatchLobbyTypeInfo::GetName() const
  {
    return "CLobby";
  }

  /**
   * Address: 0x007C0880 (FUN_007C0880, Moho::CLobbyTypeInfo::Init)
   *
   * IDA signature:
   * void __thiscall Moho::CMatchLobbyTypeInfo::Init(gpg::RType *this);
   */
  void CMatchLobbyTypeInfo::Init()
  {
    size_ = sizeof(CMatchLobby);
    AddCScriptObjectBaseToCMatchLobbyType(this);
    gpg::RType::Init();
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls gpg::LookupRType. See StaticInitPhase.h.
GPG_PREREGISTER_INIT(
  register_CMatchLobbyTypeInfo_2c77e3,
  register_CMatchLobbyTypeInfo
)
