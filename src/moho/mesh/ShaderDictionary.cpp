// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ShaderDictionary.h"

#include "scfa/core/utils/Logging.h"

namespace moho
{
  /**
   * Initializes the shader remap dictionary with all built-in
   * legacy-annotation -> modern-name aliases used by legacy mesh assets.
   */
  ShaderDictionary::ShaderDictionary()
  {
    AssignRemap("TMeshNoLighting", "Flat");
    AssignRemap("TMeshNoNormals", "VertexNormal");
    AssignRemap("TMeshAlpha", "NormalMappedAlpha");
    AssignRemap("TMeshGlow", "NormalMappedGlow");
    AssignRemap("TMeshTerrain", "NormalMappedTerrain");
    AssignRemap("Simple", "Unit");
    AssignRemap("Team", "Unit");
    AssignRemap("TMeshAlphaGlowFade", "UnitBuild");
    AssignRemap("TMeshMetalBuild", "AeonBuild");
    AssignRemap("TMeshShield", "Shield");
    AssignRemap("TMeshZFill", "ShieldFill");
    AssignRemap("TMeshAdd", "Effect");
    AssignRemap("TMeshExplosion", "Explosion");
    AssignRemap("TMeshCloud", "Cloud");
    AssignRemap("TMeshOuterCloud", "OuterCloud");
    AssignRemap("TMeshEMPNuke", "NukeEMP");
    AssignRemap("TMeshQuantumNuke", "NukeQuantum");
    AssignRemap("TMeshTemporalBubble", "TemporalBubble");
  }

  /**
   * The modern absorption fuses both lanes into one `std::unordered_map<std::string, ShaderDictionaryEntry>`; the
   * implicit destructor of `mEntries` performs the equivalent node-by-node teardown.
   */
  ShaderDictionary::~ShaderDictionary()
  {
    // Both members' `~rb_tree()` runs here, in reverse declaration order, and
    // MSVC emits both calls. The body itself says nothing.
  }

  ShaderDictionary& ShaderDictionary::Instance() noexcept
  {
    static ShaderDictionary instance{};
    return instance;
  }

  const fa::string* ShaderDictionary::Lookup(
    const fa::string& requestedShaderName
  ) const
  {
    const fa::map<fa::string, fa::string>::const_iterator it = mRemaps.find(requestedShaderName);
    return it == mRemaps.end() ? nullptr : &it->second;
  }

  bool ShaderDictionary::IsDeprecated(
    const fa::string& shaderName
  ) const
  {
    return mDeprecatedNames.contains(shaderName);
  }

  /**
   * Stores one legacy shader key -> remapped shader name pair in the dictionary and tags the entry with the current
   * dictionary generation marker.
   */
  void ShaderDictionary::AssignRemap(
    const fa::string& legacyShaderName,
    const fa::string& remappedShaderName
  )
  {
    mRemaps[legacyShaderName] = remappedShaderName;
  }

  /**
   * Resolves one shader annotation through the shader remap dictionary. A name the dictionary does not know comes back
   * unchanged, or as "Unit" when it is empty.
   */
  fa::string ResolveShaderAnnotationName(
    const fa::string& shaderName
  )
  {
    const ShaderDictionary& dictionary = ShaderDictionary::Instance();
    const fa::string* const remapped = dictionary.Lookup(shaderName);
    if (remapped == nullptr) {
      return shaderName.empty() ? fa::string("Unit") : fa::string(shaderName.view());
    }

    if (dictionary.IsDeprecated(shaderName)) {
      scfa::Warnf("Using an 'old' shader: %s", shaderName.raw_data_unsafe());
    }

    return fa::string(remapped->view());
  }
} // namespace moho
