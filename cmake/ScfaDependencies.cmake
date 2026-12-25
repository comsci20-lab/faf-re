# ScfaDependencies.cmake - puts dependencies/ into the state the build needs.
#
# Runs at configure time (the top-level CMakeLists.txt includes it) and on its own:
#   cmake -P cmake/ScfaDependencies.cmake
#
#   * Git submodules (zlib-1.2.3, FX11, vulkan, ffmpeg): initialised when
#     missing and moved when their pin changes, always with core.autocrlf=false.
#     A new one is cloned from the cache that checkouts share (cmake/ScfaDownloads.cmake)
#     and has only its pinned commit; `git fetch --unshallow` in it gets the others.
#     Git for Windows turns autocrlf on system-wide, and converted line endings
#     break the CR-exact patches.
#   * Downloads (SDL3, Dear ImGui, DXC, DirectXTex, libjuice, libdatachannel and its deps): pinned by SHA256, kept once
#     for each user (cmake/ScfaDownloads.cmake), linked from dependencies/.downloads and extracted into
#     dependencies/<name>.
#   * Patches (dependencies/patches): applied in order onto a fresh baseline. A
#     stamp file in each tree records the patches (and their hashes) it carries,
#     so a re-run does nothing and a changed patch re-creates the tree from its
#     baseline. A tree without a stamp (one made before this script) is adopted
#     as it is when its last patch is already applied (line endings aside),
#     patched when it is the baseline, and re-created from the baseline otherwise.
#
#   * The DirectX SDK (June 2010): an installed one, else its headers and libraries
#     extracted from Microsoft's installer (see scfa_dependency_dxsdk).
#
# What is missing is fetched, extracted and patched at the same time, by a process for each dependency.
#
# SCFA_DEPENDENCIES_ONLY, a list of names (dxsdk for the DirectX SDK), limits a run to those;
# the Linux build (cmake/ScfaPosix.cmake) names its own list. For example:
#   cmake -DSCFA_DEPENDENCIES_ONLY="zlib-1.2.3;monocypher" -P cmake/ScfaDependencies.cmake
# A run without it takes what Windows needs, and with SCFA_DEPENDENCIES_OF_ALL=ON also what only Linux, macOS and Android
# do. SCFA_DEPENDENCIES_BUT, such a list too, leaves those out.
#
# FFmpeg (dependencies/ffmpeg, Draiget/ffmpeg-mirror) is the unmodified 7.1.3 source
# with a faf/ CMake build; src/CMakeLists.txt compiles it into static libraries
# (see docs/graphics/SCFA_SFD_COMPATIBILITY.md).

if(CMAKE_SCRIPT_MODE_FILE)
  cmake_minimum_required(VERSION 3.25)  # standalone (cmake -P): no project policies yet
endif()
include("${CMAKE_CURRENT_LIST_DIR}/ScfaLegacyNames.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ScfaDownloads.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ScfaGitVariables.cmake")

get_filename_component(_scfa_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT SCFA_DEPENDENCIES_DIR)
  set(SCFA_DEPENDENCIES_DIR "${_scfa_root}/dependencies")
endif()
set(_scfa_patches "${SCFA_DEPENDENCIES_DIR}/patches")
if(NOT IS_DIRECTORY "${_scfa_patches}")
  message(FATAL_ERROR "Dependencies: SCFA_DEPENDENCIES_DIR is ${SCFA_DEPENDENCIES_DIR}, which has no folder patches. \
It has to be the folder dependencies of a checkout, this one's or another's: its patches and submodules are there. To \
share downloads between checkouts, name a folder with SCFA_CACHE_DIR instead.")
endif()
set(_scfa_downloads "${SCFA_DEPENDENCIES_DIR}/.downloads")
set(_scfa_lock "${_scfa_downloads}/lock")
set(_scfa_dependencies_script "${CMAKE_CURRENT_LIST_FILE}")
find_program(SCFA_GIT git REQUIRED)

# In a run that only looks (_scfa_only_look, see the end), notes that <name> is missing or out of date and leaves the
# calling function before it changes anything.
macro(_scfa_note_missing name)
  if(_scfa_only_look)
    set_property(GLOBAL APPEND PROPERTY SCFA_DEPENDENCIES_MISSING "${name}")
    return()
  endif()
endmacro()

function(_scfa_git dir out_rc)
  get_filename_component(_parent "${dir}" DIRECTORY)
  # GIT_CEILING_DIRECTORIES keeps git from treating a downloaded tree as part
  # of this repository, so patch paths resolve against the tree itself.
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${_parent}"
            "${SCFA_GIT}" -c core.autocrlf=false ${ARGN}
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
  set(${out_rc} "${_rc}" PARENT_SCOPE)
  set(_scfa_git_output "${_out}${_err}" PARENT_SCOPE)
endfunction()

# Sets <out> to the whole <path> that git named when it ran in <dir>: --path-format=absolute would need Git 2.31.
function(_scfa_git_path out dir path)
  string(STRIP "${path}" path)
  if(NOT path STREQUAL "")
    get_filename_component(path "${path}" ABSOLUTE BASE_DIR "${dir}")
  endif()
  set(${out} "${path}" PARENT_SCOPE)
endfunction()

function(_scfa_apply_patch dir patch out_rc)
  _scfa_git("${dir}" _rc apply ${ARGN} --unsafe-paths --whitespace=nowarn "${_scfa_patches}/${patch}")
  set(${out_rc} "${_rc}" PARENT_SCOPE)
  set(_scfa_git_output "${_scfa_git_output}" PARENT_SCOPE)
endfunction()

# The stamp's hashes alone, one per line: a stamp written under the patches' old names (*_faf_* before
# 2026-12-08) still describes the same tree.
function(_scfa_patch_stamp_hashes out text)
  string(REGEX REPLACE "[^\n ]+ ([0-9a-fA-F]+)\n" "\\1\n" _hashes "${text}")
  set(${out} "${_hashes}" PARENT_SCOPE)
endfunction()

# The stamp: one "<patch> <sha256>" line per patch, in order.
function(_scfa_patch_stamp_text out)
  set(_text "")
  foreach(_patch IN LISTS ARGN)
    file(SHA256 "${_scfa_patches}/${_patch}" _hash)
    string(APPEND _text "${_patch} ${_hash}\n")
  endforeach()
  set(${out} "${_text}" PARENT_SCOPE)
endfunction()

# Deletes the tree of a download, under another name: ended halfway, a configure would leave a tree without the record of
# its archive, and that one is taken for somebody's own and kept as it is.
function(_scfa_delete_tree dir)
  string(MD5 _old "${dir}")
  set(_old "${_scfa_downloads}/old-${_old}")
  file(REMOVE_RECURSE "${_old}")
  file(MAKE_DIRECTORY "${_scfa_downloads}")
  if(EXISTS "${dir}")
    file(RENAME "${dir}" "${_old}" RESULT _failed)
    if(_failed)
      message(FATAL_ERROR "Dependencies: ${dir} has to be replaced, and another program uses it: ${_failed}")
    endif()
  endif()
  file(REMOVE_RECURSE "${_old}")
endfunction()

# Re-creates a tree from its baseline: a fresh extraction for a download, a
# hard reset and clean for a submodule. What a submodule holds besides its
# patch stamp (edits and new files, its patches' changes among them) goes into
# its own stash first, so a reset never deletes anyone's work (issue #644);
# configure stops if it can't be kept.
function(_scfa_rebaseline name kind)
  set(_dir "${SCFA_DEPENDENCIES_DIR}/${name}")
  if(kind STREQUAL "submodule")
    _scfa_git("${_dir}" _rc status --porcelain --untracked-files=all)
    if(NOT _rc EQUAL 0)
      message(FATAL_ERROR "Dependencies: could not read the state of dependencies/${name}, so it is left as it is:\n"
                          "${_scfa_git_output}")
    endif()
    string(REGEX REPLACE "\\?\\? \\.(scfa|faf)-patches\n?" "" _changes "${_scfa_git_output}")
    string(STRIP "${_changes}" _changes)
    if(NOT _changes STREQUAL "")
      _scfa_git("${_dir}" _rc stash push --include-untracked -q
                -m "scfa-re configure: dependencies/${name} as it was before configure reset it")
      if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "Dependencies: dependencies/${name} has changes a reset would delete, and they could not "
                            "be kept in its stash:\n${_scfa_git_output}\nCommit or stash them, then configure again.")
      endif()
      message(NOTICE "NOTE: dependencies/${name} held changes of its own or of its patches; they are in its "
                     "stash before the reset (git -C dependencies/${name} stash show -p --include-untracked)")
    endif()
    # Without an index the reset writes every file, also one that a global autocrlf converted when someone checked the
    # submodule out by hand: git takes that one for unchanged.
    _scfa_git("${_dir}" _rc rm -r -q --cached .)
    _scfa_git("${_dir}" _rc reset --hard -q)
    _scfa_git("${_dir}" _rc2 clean -fdxq)
    if(_rc OR _rc2)
      message(FATAL_ERROR "Dependencies: could not reset dependencies/${name}: ${_scfa_git_output}")
    endif()
  else()
    _scfa_delete_tree("${_dir}")
    _scfa_download_tree(${name})
  endif()
endfunction()

# Applies the patches of one tree, see the header.
function(scfa_dependency_patches name kind)
  if((SCFA_DEPENDENCIES_ONLY AND NOT name IN_LIST SCFA_DEPENDENCIES_ONLY) OR name IN_LIST SCFA_DEPENDENCIES_BUT)
    return()
  endif()
  set(_dir "${SCFA_DEPENDENCIES_DIR}/${name}")
  set(_stamp "${_dir}/.scfa-patches")
  # The stamp's name before 2026-12-08. It is read, not removed: an older checkout sharing this folder keeps using it.
  set(_old_stamp "${_dir}/.faf-patches")
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    # A changed patch re-runs configure on the next build, which re-applies it.
    foreach(_patch IN LISTS ARGN)
      set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_scfa_patches}/${_patch}")
    endforeach()
  endif()
  _scfa_patch_stamp_text(_want ${ARGN})
  if(NOT EXISTS "${_stamp}" AND EXISTS "${_old_stamp}")
    file(READ "${_old_stamp}" _old)
    _scfa_patch_stamp_hashes(_old_hashes "${_old}")
    _scfa_patch_stamp_hashes(_want_hashes "${_want}")
    if(_old_hashes STREQUAL _want_hashes)
      file(WRITE "${_stamp}" "${_want}")
      return()
    endif()
    file(COPY_FILE "${_old_stamp}" "${_stamp}")
  endif()
  if(EXISTS "${_stamp}")
    file(READ "${_stamp}" _have)
    if(_have STREQUAL _want)
      return()
    endif()
    _scfa_note_missing(${name})
    message(STATUS "Dependencies: patches for dependencies/${name} changed, re-creating it from its baseline")
    _scfa_rebaseline(${name} ${kind})
  else()
    _scfa_note_missing(${name})
    # Already patched, whatever its line endings (an older copy may have been
    # converted to CRLF): the patches are not applied a second time.
    list(GET ARGN -1 _last)
    _scfa_apply_patch("${_dir}" "${_last}" _rc --reverse --check --ignore-whitespace)
    if(_rc EQUAL 0)
      message(STATUS "Dependencies: dependencies/${name} already carries its patches")
      file(WRITE "${_stamp}" "${_want}")
      return()
    endif()
    # Neither patched nor the baseline (an older copy, other line endings, local
    # edits): start over from the baseline.
    list(GET ARGN 0 _first)
    _scfa_apply_patch("${_dir}" "${_first}" _rc --check)
    if(NOT _rc EQUAL 0)
      message(STATUS "Dependencies: dependencies/${name} is not its baseline, re-creating it")
      _scfa_rebaseline(${name} ${kind})
    endif()
  endif()
  foreach(_patch IN LISTS ARGN)
    _scfa_apply_patch("${_dir}" "${_patch}" _rc)
    if(NOT _rc EQUAL 0)
      message(FATAL_ERROR "Dependencies: ${_patch} does not apply to dependencies/${name}:\n${_scfa_git_output}\n"
                          "Delete dependencies/${name} (or reset the submodule) and configure again.")
    endif()
    message(STATUS "Dependencies: applied ${_patch}")
  endforeach()
  file(WRITE "${_stamp}" "${_want}")
endfunction()

# --- Submodules -----------------------------------------------------------------------
function(scfa_dependency_submodule name)
  if((SCFA_DEPENDENCIES_ONLY AND NOT name IN_LIST SCFA_DEPENDENCIES_ONLY) OR name IN_LIST SCFA_DEPENDENCIES_BUT)
    return()
  endif()
  set(_dir "${SCFA_DEPENDENCIES_DIR}/${name}")
  _scfa_git("${_scfa_root}" _rc ls-files -s -- "dependencies/${name}")
  string(REGEX MATCH "^160000 ([0-9a-f]+)" _m "${_scfa_git_output}")
  set(_want "${CMAKE_MATCH_1}")
  set(_from_cache "")
  set(_whole "")
  if(_want)
    scfa_cache_use("${name}" "downloads/${_want}.git")
  endif()
  if(EXISTS "${_dir}/.git")
    if(NOT _want)
      return()
    endif()
    # Together, because each configure asks this, and starting git is slow on Windows.
    _scfa_git("${_dir}" _rc rev-parse HEAD --git-path index)
    string(REGEX MATCH "^([^\n]*)\n([^\n]*)" _m "${_scfa_git_output}")
    set(_have "${CMAKE_MATCH_1}")
    _scfa_git_path(_index "${_dir}" "${CMAKE_MATCH_2}")
    if(_have STREQUAL _want)
      if(NOT _rc EQUAL 0 OR EXISTS "${_index}" OR IS_DIRECTORY "${_dir}/.git"
          OR NOT _dir STREQUAL "${_scfa_root}/dependencies/${name}")
        return()
      endif()
      # git writes the index last, so an earlier configure was stopped while git wrote the files. Without the file .git,
      # which names the repository, git writes them all again. They have no patches then, so no stamp may say so.
      file(REMOVE "${_dir}/.git" "${_dir}/.scfa-patches")
    endif()
  endif()
  if(EXISTS "${_dir}/.git")
    # Follow a pin change (a pull that moved the gitlink): back to the baseline,
    # check out the new commit, and let scfa_dependency_patches re-apply.
    _scfa_note_missing(${name})
    message(STATUS "Dependencies: moving dependencies/${name} to ${_want}")
    _scfa_rebaseline(${name} submodule)
  else()
    _scfa_note_missing(${name})
    message(STATUS "Dependencies: fetching submodule dependencies/${name}")
    # The cache stands in for the server in this one command, so the clone's origin is still the server.
    _scfa_git("${_scfa_root}" _rc config --get "submodule.dependencies/${name}.url")
    if(NOT _rc EQUAL 0)
      _scfa_git("${_scfa_root}" _rc config --file .gitmodules --get "submodule.dependencies/${name}.url")
    endif()
    string(STRIP "${_scfa_git_output}" _url)
    if(_rc EQUAL 0 AND _want)
      scfa_download_commit(_shared "${_url}" "${_want}")
      if(_shared)
        # Not with -c, where the name of a setting ends at its first `=`, and the folder's name may have one.
        set(_n "$ENV{GIT_CONFIG_COUNT}")
        if(NOT _n)
          set(_n 0)
        endif()
        math(EXPR _next "${_n} + 1")
        math(EXPR _count "${_n} + 2")
        set(_from_cache "${CMAKE_COMMAND}" -E env GIT_CONFIG_COUNT=${_count}
          GIT_CONFIG_KEY_${_n}=protocol.file.allow GIT_CONFIG_VALUE_${_n}=always
          "GIT_CONFIG_KEY_${_next}=url.file://${_shared}.insteadOf" "GIT_CONFIG_VALUE_${_next}=${_url}")
        # It has one commit anyway, and Git 2.34 (Ubuntu 22.04) cannot make a shallow clone of a shallow repository.
        set(_whole --no-recommend-shallow)
      endif()
    endif()
  endif()
  set(_update "${SCFA_GIT}" ${SCFA_GIT_SILENCE} -c core.autocrlf=false submodule update --init)
  if(_from_cache)
    _scfa_git("${_scfa_root}" _rc rev-parse --git-path "modules/dependencies/${name}")
    _scfa_git_path(_repository "${_scfa_root}" "${_scfa_git_output}")
    # What git may have made when it fails. In this checkout, also when SCFA_DEPENDENCIES_DIR is another's.
    set(_new "")
    foreach(_path "${_repository}" "${_scfa_root}/dependencies/${name}/.git")
      if(NOT EXISTS "${_path}")
        list(APPEND _new "${_path}")
      endif()
    endforeach()
    execute_process(COMMAND ${_from_cache} ${_update} ${_whole} -- "dependencies/${name}"
      WORKING_DIRECTORY "${_scfa_root}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
    scfa_end_download_commit("${_want}")
    if(_rc EQUAL 0)
      set(_update "")
    else()
      # Nothing else in the folder goes, because it may be somebody's. git writes the files there only when it has the
      # whole repository, with every object checked. That one stays then, and without the file .git, which names it, git
      # checks it out once more, over half-written files too. A repository from before stays anyway.
      execute_process(COMMAND "${SCFA_GIT}" --git-dir "${_repository}" rev-parse --quiet --verify "HEAD^{commit}"
        RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
      if(_rc EQUAL 0)
        list(REMOVE_ITEM _new "${_repository}")
      endif()
      file(REMOVE_RECURSE ${_new})
      scfa_check_commit(_state "${_want}")
      message(NOTICE "Dependencies: getting ${name} from the shared cache failed: its ${_state}. Next: ${_url}")
    endif()
  endif()
  if(_update)
    execute_process(COMMAND ${_update} -- "dependencies/${name}"
      WORKING_DIRECTORY "${_scfa_root}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _err)
  endif()
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "Dependencies: git submodule update failed for dependencies/${name}:\n${_err}")
  endif()
  # Keep the setting for later checkouts.
  _scfa_git("${_dir}" _rc config core.autocrlf false)
endfunction()

# --- Downloads ------------------------------------------------------------------------
# libjuice (MPL-2.0): the ICE agent behind src/netlink (issue #228). The tag's
# source archive; cmake/deps/libjuice builds it.
set(_scfa_download_libjuice
    "https://github.com/paullouisageneau/libjuice/archive/refs/tags/v1.7.6.tar.gz"
    "eeff67ebd5c163e219d93dc1957ec0c60bf9d9e3df5fcf4e7560fdd71d4db062"
    "libjuice-1.7.6"
    "libjuice-1.7.6.tar.gz")
# libplum (MPL-2.0): port mapping on the router (UPnP-IGD, NAT-PMP, PCP) for a server game the player hosts
# (issue #802). The tag's source archive; cmake/deps/libplum builds it.
set(_scfa_download_libplum
    "https://github.com/paullouisageneau/libplum/archive/refs/tags/v0.6.0.tar.gz"
    "f8b2290f94b5b38ab26f5b07cb8204eb3af218adbf434a9f0a227e90d80a320c"
    "libplum-0.6.0"
    "libplum-0.6.0.tar.gz")
# libdatachannel (MPL-2.0) and what it needs for WebRTC data channels (issue
# #238): usrsctp (BSD-3-Clause) and plog (MIT) at the commits libdatachannel
# 0.24.6 pins as submodules, Mbed TLS 3.6 LTS (Apache-2.0) for DTLS. Its
# libjuice submodule is the v1.7.4 tag; it uses scfa_juice (1.7.6 above) instead,
# whose public headers are the same as 1.7.4's.
# cmake/deps/libdatachannel builds them.
set(_scfa_download_libdatachannel
    "https://github.com/paullouisageneau/libdatachannel/archive/refs/tags/v0.24.6.tar.gz"
    "22a66aebebd8dae561d8e5181da96f2fcc203e067c5b2186c07b39af913464c0"
    "libdatachannel-0.24.6"
    "libdatachannel-0.24.6.tar.gz")
set(_scfa_download_usrsctp
    "https://github.com/sctplab/usrsctp/archive/fec583d54493f879d2ae44a743423bf8a04371ab.tar.gz"
    "e5c114afe73c9a0ec419fab5f5b3f63f3ce57b09b90d06ea85e63dca8aed3e7c"
    "usrsctp-fec583d54493f879d2ae44a743423bf8a04371ab"
    "usrsctp-fec583d5.tar.gz")
set(_scfa_download_plog
    "https://github.com/SergiusTheBest/plog/archive/94899e0b926ac1b0f4750bfbd495167b4a6ae9ef.tar.gz"
    "92a08bce559b5f28aa88d3fd9071567414b9f43a83fe2a05a6dd14f1da536072"
    "plog-94899e0b926ac1b0f4750bfbd495167b4a6ae9ef"
    "plog-94899e0b.tar.gz")
set(_scfa_download_mbedtls
    "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2"
    "a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6"
    "mbedtls-3.6.7")
set(_scfa_download_dxc
    "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/dxc_2026_09_29.zip"
    "ad31b1fc8443175d204f77a611fdb3ef2ec42759bdc2f1167368de24a4a7e7f1"
    "")
# Monocypher 4.0.2 (BSD-2-Clause or CC0): the net channel's AEAD (src/remote/net,
# issue #145). The tag's source archive; cmake/deps/monocypher builds it.
set(_scfa_download_monocypher
    "https://github.com/LoupVaillant/Monocypher/archive/refs/tags/4.0.2.tar.gz"
    "bc1ca30b1b2654e4e7daf2492c0d204200e55137f23fda6b7142fd7d523bd6b4"
    "Monocypher-4.0.2")
# Zstandard 1.5.7 (BSD-3-Clause): packs a returning player's save (issue #275). The release
# archive; cmake/deps/zstd builds it.
set(_scfa_download_zstd
    "https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz"
    "eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3"
    "zstd-1.5.7")
# libarchive 3.8.11 (BSD-2-Clause): reads the zip, rar, 7z or tar a player imports Forged Alliance's files from on
# Android (src/update/FaArchiveAndroid.cpp). The release archive; cmake/deps/libarchive builds its readers.
set(_scfa_download_libarchive
    "https://github.com/libarchive/libarchive/releases/download/v3.8.11/libarchive-3.8.11.tar.gz"
    "900fe9fc7237c2b04f090f3c3648de8fe597525771f5035016537ce2d667d12b"
    "libarchive-3.8.11")
# XZ Utils 5.8.5 (liblzma 0BSD): the LZMA decoders libarchive reads 7z archives with, on Android. The release archive;
# cmake/deps/xz builds liblzma's decoders.
set(_scfa_download_xz
    "https://github.com/tukaani-project/xz/releases/download/v5.8.5/xz-5.8.5.tar.gz"
    "7393bd41ebac79c9817547f27b599a55db5574978f5902453f5a9e6665fec789"
    "xz-5.8.5")

# FreeType 2.15.0 (FTL): reads font outlines for MSDF text (moho/render/font, issue #306). The
# release archive, checksum from the release announcement; cmake/deps/freetype builds it as a
# static library with only what that needs.
set(_scfa_download_freetype
    "https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.gz"
    "9186627467a616d9a9e3e574748ac0c45fa77398e6364edef3041a8ba8d92f64"
    "freetype-2.15.0")
# The same archive (same checksum) from savannah's mirror redirector and from SourceForge, tried in
# that order when download.savannah.gnu.org fails (it answered 502 on 2026-11-30 and failed CI).
set(_scfa_download_mirrors_freetype
    "https://download-mirror.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.gz"
    "https://sourceforge.net/projects/freetype/files/freetype2/2.15.0/freetype-2.15.0.tar.gz/download")
# msdfgen 1.13 (MIT): generates MSDF glyphs from those outlines (issue #306). The tag's source
# archive; cmake/deps/msdfgen builds the static library.
set(_scfa_download_msdfgen
    "https://github.com/Chlumsky/msdfgen/archive/refs/tags/v1.13.tar.gz"
    "93cd1ad8918c1a78c5c96e82d4f4c77f0eb86c2e7e8579a0967e54196c4b7167"
    "msdfgen-1.13"
    "msdfgen-1.13.tar.gz")
# meshoptimizer 1.3 (MIT): makes a model's coarser triangle lists (moho/mesh/MeshAutoLod.cpp). The tag's
# source archive; cmake/deps/meshoptimizer builds it.
set(_scfa_download_meshoptimizer
    "https://github.com/zeux/meshoptimizer/archive/refs/tags/v1.3.tar.gz"
    "ca4f47d451201593904b9e3067fa54b65db94bc34ab5173864950862b748a145"
    "meshoptimizer-1.3"
    "meshoptimizer-1.3.tar.gz")
# lunasvg 3.5.0 with the plutovg 1.3.1 it carries (both MIT): draws the interface's vector panels
# (moho/ui/UiArt.cpp, ScfaUi_Svg). The tag's source archive; cmake/deps/lunasvg builds one static library.
set(_scfa_download_lunasvg
    "https://github.com/sammycage/lunasvg/archive/refs/tags/v3.5.0.tar.gz"
    "1abf1472ee6c4d19797916e8cc3c2e4b628e0d81178ffac60bdb0d457e32c690"
    "lunasvg-3.5.0"
    "lunasvg-3.5.0.tar.gz")
# Exo 2 by Natanael Gama (SIL Open Font License 1.1, OFL.txt in the tree): the design's face for the interface's
# labels and titles, packed into scfa-ui.nx2 (tools/ui-textures/build.py --font). The repository at 182060cd, whose
# fonts/ttf holds the static weights.
set(_scfa_download_exo2
    "https://github.com/NDISCOVER/Exo-2.0/archive/182060cd38adf3cde0d22add3f8009d30bd48cde.tar.gz"
    "d0204b85ea9d93f2cc382b79c9074dfe2d45091e74d893b3d8053a23dd2f63a5"
    "Exo-2.0-182060cd38adf3cde0d22add3f8009d30bd48cde"
    "exo2-182060cd.tar.gz")
# GoogleTest 1.15.2 (BSD-3-Clause): the tests' framework (tests/README.md). The tag's source
# archive; cmake/deps/googletest builds gtest and gtest_main without gmock.
set(_scfa_download_googletest
    "https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz"
    "7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926"
    "googletest-1.15.2"
    "googletest-1.15.2.tar.gz")

# DirectXTex may2026 (MIT): decodes textures when d3dx11_43.dll is missing
# (scfa/gal/backends/common/ImageCodecDirectXTex.cpp, issue #318). The tag's source archive;
# cmake/deps/directxtex builds its CPU code.
set(_scfa_download_DirectXTex
    "https://github.com/microsoft/DirectXTex/archive/refs/tags/may2026.tar.gz"
    "204ae68a66fb15d87867d836efbac9ae5aa799ca2a1867024d96a8168fa3651f"
    "DirectXTex-may2026"
    "DirectXTex-may2026.tar.gz")

# DirectX-Headers 1.619.5 (MIT): the DXGI format numbers (dxgiformat.h) the Vulkan backend and
# the texture code use, and the D3D12 shader reflection structures DXC fills in, on Linux, which
# has no Windows SDK (the Linux client, issue #255). The tag's source archive; headers only.
# Windows builds use the Windows SDK's copies, so only a run that names it downloads it.
set(_scfa_download_DirectX-Headers
    "https://github.com/microsoft/DirectX-Headers/archive/refs/tags/v1.619.5.tar.gz"
    "24a0b7d8079a2dbbc90753c0d8bc812040d052acce2302e69a97c5d873b313b8"
    "DirectX-Headers-1.619.5"
    "DirectX-Headers-1.619.5.tar.gz")

# SDL 3.4.18 (zlib): the client's window, input, dialogs and developer-window renderer on every
# platform (issues #256, #407), the Linux client's audio output and FAudio's platform layer. The
# release archive; cmake/deps/sdl3 (Windows) and cmake/ScfaPosixClient.cmake build it static.
set(_scfa_download_SDL3
    "https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz"
    "9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3"
    "SDL3-3.4.18")
# FAudio 26.10 (zlib): XACT3 (FACT) and X3DAudio (F3DAudio) for the Linux client's sound (issue
# #258), the same reimplementation Wine's XACT uses. The tag's source archive;
# cmake/ScfaPosixClient.cmake builds it static over SDL3. Linux only.
set(_scfa_download_FAudio
    "https://github.com/FNA-XNA/FAudio/archive/refs/tags/26.10.tar.gz"
    "c508f297ec8d065b456b2d9d74bab89ffc84ac3afbcb428bd54e40f09f8b901e"
    "FAudio-26.10"
    "FAudio-26.10.tar.gz")

# DXC v1.9.2609 for Linux (the same release as the dxc entry above): libdxcompiler.so and libdxil.so
# and the headers, for the Linux client's shader compiler (platform/posix/dxc/DxcGlue.cpp). The
# release archive has no top folder. Linux only.
set(_scfa_download_dxc-linux
    "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/linux_dxc_2026_09_28.x86_x64.tar.gz"
    "96faadc7f5c282d2ffda49804beb4c3ee38127bc252b723234e3c5cdf7aa39a1"
    "")

# DirectXMath jun2026 (MIT): the math library DirectXTex needs off Windows, where the Windows SDK
# doesn't provide it (the Linux client's textures, issue #255). The tag's source archive; headers
# only. Linux only.
set(_scfa_download_DirectXMath
    "https://github.com/microsoft/DirectXMath/archive/refs/tags/jun2026.tar.gz"
    "cb46002679b16a25fd11d0a2a13f6a7c7bf9c51bf04258fb5485e5b839da8474"
    "DirectXMath-jun2026"
    "DirectXMath-jun2026.tar.gz")
# stb at 003501f6 (public domain or MIT): stb_image and stb_image_write read and write the PNG, BMP
# and JPG files WIC handles on Windows, for the Linux client (scfa/gal/backends/common/
# ImageCodecDirectXTex.cpp). stb has no releases; a commit's archive. Linux only.
set(_scfa_download_stb
    "https://github.com/nothings/stb/archive/003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5.tar.gz"
    "a6c31950b3bdf05eb92258768ba2a11bd44449490574b1aac67028452288c40d"
    "stb-003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5"
    "stb-003501f6.tar.gz")

# Dear ImGui 1.92.4, docking branch (MIT): the map editor's panels (src/editor, .plans/map-editor).
# The tag's source archive; cmake/deps/imgui builds the core and the Win32 platform backend.
set(_scfa_download_imgui
    "https://github.com/ocornut/imgui/archive/refs/tags/v1.92.4-docking.tar.gz"
    "c5e2053afc707c70385431ed85c500b108b521784a3f6a7a31ea17583aab89a2"
    "imgui-1.92.4-docking"
    "imgui-v1.92.4-docking.tar.gz")

# MoltenVK 1.4.2 (Apache-2.0): Vulkan over Metal for the macOS client (issue #263), the release's
# prebuilt macOS dylib (MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib), copied next to
# scfa_client and loaded directly, with no Vulkan loader (scfa/gal/backends/vulkan/VulkanLoader.cpp).
# macOS only.
set(_scfa_download_MoltenVK
    "https://github.com/KhronosGroup/MoltenVK/releases/download/v1.4.2/MoltenVK-macos.tar"
    "f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e"
    "MoltenVK"
    "MoltenVK-1.4.2-macos.tar")

# DXC v1.9.2609 from source (University of Illinois/NCSA and Apache-2.0 with LLVM exception) for the
# macOS client's shader compiler: Microsoft ships no macOS build, and the same release as the Windows
# (dxc) and Linux (dxc-linux) entries compiles the same SPIR-V everywhere. The tag's source archive
# leaves out DXC's submodules, so the three it needs for SPIR-V and reflection are their own entries,
# at the commits the tag pins (external/ in the tag). cmake/ScfaPosixClient.cmake builds dxcompiler.
# macOS only.
set(_scfa_download_dxc-source
    "https://github.com/microsoft/DirectXShaderCompiler/archive/refs/tags/v1.9.2609.tar.gz"
    "05b8e9622f9b147156998e6aab38d71997ec8391038e7302c703e9ca2448dfed"
    "DirectXShaderCompiler-1.9.2609"
    "DirectXShaderCompiler-1.9.2609.tar.gz")
set(_scfa_download_dxc-spirv-headers
    "https://github.com/KhronosGroup/SPIRV-Headers/archive/496543121ce6419f23d6fa5d7194ba66c36212d2.tar.gz"
    "a9bb9c48713245eacf97cc539b6f1d45405a92d8813f8b82e635f0a085ee9898"
    "SPIRV-Headers-496543121ce6419f23d6fa5d7194ba66c36212d2"
    "SPIRV-Headers-49654312.tar.gz")
set(_scfa_download_dxc-spirv-tools
    "https://github.com/KhronosGroup/SPIRV-Tools/archive/ef96ed763b43b59b33b31b362f09a02b729fa1c9.tar.gz"
    "82c62146083fd558735a3171cf97cfc47903ca7d368482e87f94bd44883c0f00"
    "SPIRV-Tools-ef96ed763b43b59b33b31b362f09a02b729fa1c9"
    "SPIRV-Tools-ef96ed76.tar.gz")
set(_scfa_download_dxc-directx-headers
    "https://github.com/microsoft/DirectX-Headers/archive/980971e835876dc0cde415e8f9bc646e64667bf7.tar.gz"
    "b5a4b6d8806ff7f29f19879f83d015dbe8740676d4ca0b48647a789cc7773c4e"
    "DirectX-Headers-980971e835876dc0cde415e8f9bc646e64667bf7"
    "DirectX-Headers-980971e8.tar.gz")

# Sets <out> to the name of a dependency's archive.
function(_scfa_archive_name out name)
  list(LENGTH _scfa_download_${name} _n)
  # An optional fourth entry names the cached archive, for URLs whose file
  # name says nothing (a tag archive is just "v1.7.6.tar.gz").
  if(_n GREATER 3)
    list(GET _scfa_download_${name} 3 _file)
  else()
    list(GET _scfa_download_${name} 0 _url)
    get_filename_component(_file "${_url}" NAME)
  endif()
  set(${out} "${_file}" PARENT_SCOPE)
endfunction()

# Sets <out> to one SHA-256 for the names and the contents of all files in <folder>.
function(_scfa_folder_sha256 out folder)
  scfa_glob_pattern(_pattern "${folder}")
  file(GLOB_RECURSE _files LIST_DIRECTORIES FALSE RELATIVE "${folder}" "${_pattern}/*")
  list(SORT _files)
  set(_all "")
  foreach(_file IN LISTS _files)
    file(SHA256 "${folder}/${_file}" _sha256)
    string(APPEND _all "${_sha256}  ${_file}\n")
  endforeach()
  string(SHA256 _all "${_all}")
  set(${out} "${_all}" PARENT_SCOPE)
endfunction()

# Unpacks the archive <file> with this SHA-256 into <scratch>, a folder for nothing else. <only> is what to take of it,
# "" for everything; the URLs follow. With <contents>, the SHA-256 of all that comes out (_scfa_folder_sha256), that alone
# decides whether it worked, and not what the unpacker says.
function(_scfa_unpack scratch file sha256 only contents)
  if(only)
    list(PREPEND only PATTERNS)
  endif()
  # The archive may be one file for all checkouts, and an older commit in one of them writes into it at any time. So
  # what is checked and unpacked is a copy that nobody else has. One that is wrong already gets the archive fetched
  # again.
  set(_own "${scratch}.archive")
  foreach(_try first second)
    scfa_download(_archive "${file}" "${sha256}" ${ARGN})
    if(NOT _archive)
      message(FATAL_ERROR "Dependencies: download failed:${_archive_failure}")
    endif()
    file(COPY_FILE "${_archive}" "${_own}")
    scfa_has_sha256(_right "${_own}" "${sha256}")
    if(_right)
      break()
    endif()
  endforeach()
  if(NOT _right)
    message(FATAL_ERROR "Dependencies: something keeps changing ${_archive}. Configure again when it is done.")
  endif()
  file(REMOVE_RECURSE "${scratch}")
  # The files are as new as this moment, not as old as in the archive: Ninja compares times, and in a folder that is kept
  # the objects of the version before would look newer than the sources of this one.
  # https://github.com/Draiget/scfa-re/issues/645
  if(contents)
    # In a process of its own, as the first complaint of the unpacker ends the script that asked for it.
    file(MAKE_DIRECTORY "${scratch}")
    list(REMOVE_AT only 0)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar xf "${_own}" --touch -- ${only} WORKING_DIRECTORY "${scratch}"
      OUTPUT_VARIABLE _said ERROR_VARIABLE _said)
    _scfa_folder_sha256(_out "${scratch}")
    if(NOT _out STREQUAL contents)
      message(FATAL_ERROR "Dependencies: CMake ${CMAKE_VERSION} does not unpack ${file} rightly. ${_said}")
    endif()
  else()
    file(ARCHIVE_EXTRACT INPUT "${_own}" DESTINATION "${scratch}" TOUCH ${only})
  endif()
  file(REMOVE "${_own}")
endfunction()

function(_scfa_download_tree name)
  list(GET _scfa_download_${name} 0 _url)
  list(GET _scfa_download_${name} 1 _sha256)
  list(LENGTH _scfa_download_${name} _n)
  set(_root "")
  if(_n GREATER 2)
    list(GET _scfa_download_${name} 2 _root)
  endif()
  _scfa_archive_name(_file ${name})
  string(REPLACE "/" "-" _scratch_name "${name}")
  set(_scratch "${_scfa_downloads}/extract-${_scratch_name}")
  # _scfa_download_mirrors_<name>, when set, lists other URLs of the same archive.
  _scfa_unpack("${_scratch}" "${_file}" "${_sha256}" "" "" "${_url}" ${_scfa_download_mirrors_${name}})
  get_filename_component(_parent "${SCFA_DEPENDENCIES_DIR}/${name}" DIRECTORY)
  file(MAKE_DIRECTORY "${_parent}")
  set(_tree "${_scratch}")
  if(_root)
    string(APPEND _tree "/${_root}")
  endif()
  # Before the tree gets its name: a configure that is killed in between would leave one that no new pin replaces.
  file(WRITE "${_tree}/.scfa-download" "${_sha256}\n")
  file(RENAME "${_tree}" "${SCFA_DEPENDENCIES_DIR}/${name}")
  file(REMOVE_RECURSE "${_scratch}")
endfunction()

function(scfa_dependency_download name)
  if((SCFA_DEPENDENCIES_ONLY AND NOT name IN_LIST SCFA_DEPENDENCIES_ONLY) OR name IN_LIST SCFA_DEPENDENCIES_BUT)
    return()
  endif()
  _scfa_archive_name(_file ${name})
  list(GET _scfa_download_${name} 1 _sha256)
  scfa_use_download(${name} "${_file}" "${_sha256}")
  set(_dir "${SCFA_DEPENDENCIES_DIR}/${name}")
  if(EXISTS "${_dir}")
    # A tree this script extracted records its archive's checksum (in .faf-download before 2026-12-08). When the pin
    # has moved to another version since, the tree is extracted again (and its patches applied again); a tree without
    # the record (made before this script) is kept as it is.
    set(_record "${_dir}/.scfa-download")
    if(NOT EXISTS "${_record}")
      set(_record "${_dir}/.faf-download")
    endif()
    if(NOT EXISTS "${_record}")
      return()
    endif()
    file(STRINGS "${_record}" _have LIMIT_COUNT 1)
    list(GET _scfa_download_${name} 1 _want)
    if(_have STREQUAL _want)
      return()
    endif()
    _scfa_note_missing(${name})
    message(STATUS "Dependencies: ${name} is pinned to another archive now; extracting it again")
    _scfa_delete_tree("${_dir}")
  endif()
  _scfa_note_missing(${name})
  _scfa_download_tree(${name})
endfunction()

# --- DirectX SDK (June 2010) -----------------------------------------------------------
# An installed SDK is used as it is. Only when none is found, or the one found is not
# June 2010 (D3DX_SDK_VERSION 43), are its Include and Lib folders extracted from
# Microsoft's installer into dependencies/dxsdk; nothing is installed. Its licence
# does not allow redistributing them, so they come from Microsoft, not from here.
set(_scfa_dxsdk_url
    "https://download.microsoft.com/download/A/E/7/AE743F1F-632B-4809-87A9-AA1BB3458E31/DXSDK_Jun10.exe")
set(_scfa_dxsdk_sha256 "705271dc83bfee54d9b94e028426e288d5f070784b7446d164f48ecfbb2a02cb")
# Of its Include and Lib folders. The unpacker of CMake 4.5 (libarchive 3.8.9) gives them out and then refuses a part of
# the archive that nobody asked for ("LZX decompression failed"), so what it gave out is what is looked at.
set(_scfa_dxsdk_contents "f89eaea8edc4572e4caf3285f82ebc7f7fbe352d640eea0cb20ff9a9adb30e96")

function(_scfa_dxsdk_is_june2010 dir out)
  set(${out} FALSE PARENT_SCOPE)
  if(EXISTS "${dir}/Include/d3dx9core.h" AND EXISTS "${dir}/Lib/x86/d3dx9.lib" AND EXISTS "${dir}/Lib/x64/d3dx9.lib")
    file(STRINGS "${dir}/Include/d3dx9core.h" _version REGEX "^#define D3DX_SDK_VERSION 43")
    if(_version)
      set(${out} TRUE PARENT_SCOPE)
    endif()
  endif()
endfunction()

function(scfa_dependency_dxsdk)
  if((SCFA_DEPENDENCIES_ONLY AND NOT "dxsdk" IN_LIST SCFA_DEPENDENCIES_ONLY) OR "dxsdk" IN_LIST SCFA_DEPENDENCIES_BUT)
    return()
  endif()
  set(_candidates "")
  if(NOT SCFA_DXSDK_FORCE_DOWNLOAD)  # SCFA_DXSDK_FORCE_DOWNLOAD=ON tests the fallback
    if(SCFA_DXSDK_DIR)
      list(APPEND _candidates "${SCFA_DXSDK_DIR}")
    endif()
    if(DEFINED ENV{DXSDK_DIR})
      file(TO_CMAKE_PATH "$ENV{DXSDK_DIR}" _env)
      list(APPEND _candidates "${_env}")
    endif()
    list(APPEND _candidates "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)")
  endif()
  list(APPEND _candidates "${SCFA_DEPENDENCIES_DIR}/dxsdk")
  foreach(_dir IN LISTS _candidates)
    string(REGEX REPLACE "/$" "" _dir "${_dir}")
    _scfa_dxsdk_is_june2010("${_dir}" _ok)
    if(_ok)
      set(_found "${_dir}")
      break()
    endif()
  endforeach()
  if(NOT _found)
    _scfa_note_missing(dxsdk)
    message(STATUS "Dependencies: no DirectX SDK (June 2010) found, extracting its headers and libraries from "
                   "${_scfa_dxsdk_url}")
    scfa_use_download(dxsdk DXSDK_Jun10.exe "${_scfa_dxsdk_sha256}")
    set(_scratch "${_scfa_downloads}/extract-dxsdk")
    _scfa_unpack("${_scratch}" DXSDK_Jun10.exe "${_scfa_dxsdk_sha256}" "DXSDK/Include/*;DXSDK/Lib/*"
      "${_scfa_dxsdk_contents}" "${_scfa_dxsdk_url}")
    _scfa_delete_tree("${SCFA_DEPENDENCIES_DIR}/dxsdk")
    file(RENAME "${_scratch}/DXSDK" "${SCFA_DEPENDENCIES_DIR}/dxsdk")
    file(REMOVE_RECURSE "${_scratch}")
    set(_found "${SCFA_DEPENDENCIES_DIR}/dxsdk")
    _scfa_dxsdk_is_june2010("${_found}" _ok)
    if(NOT _ok)
      message(FATAL_ERROR "Dependencies: the extracted DirectX SDK is incomplete: ${_found}")
    endif()
  endif()
  if(NOT _found STREQUAL "${SCFA_DXSDK_DIR}")
    message(STATUS "Dependencies: DirectX SDK (June 2010): ${_found}")
  endif()
  if(NOT CMAKE_SCRIPT_MODE_FILE)
    set(SCFA_DXSDK_DIR "${_found}" CACHE PATH "DirectX SDK (June 2010): D3DX9, XACT3, X3DAudio" FORCE)
  endif()
endfunction()

# --- The dependencies -------------------------------------------------------------------
function(_scfa_dependencies)
  scfa_dependency_dxsdk()
  scfa_dependency_submodule(zlib-1.2.3)
  scfa_dependency_submodule(FX11)
  scfa_dependency_submodule(vulkan)
  scfa_dependency_submodule(ffmpeg)
  scfa_dependency_download(dxc)
  scfa_dependency_download(libjuice)
  scfa_dependency_download(libplum)
  scfa_dependency_download(libdatachannel)
  scfa_dependency_download(usrsctp)
  scfa_dependency_download(plog)
  scfa_dependency_download(mbedtls)
  scfa_dependency_download(monocypher)
  scfa_dependency_download(DirectXTex)
  scfa_dependency_download(imgui)
  scfa_dependency_download(SDL3)
  if(SCFA_DEPENDENCIES_ONLY OR SCFA_DEPENDENCIES_OF_ALL)
    # Not for Windows, dxc-linux for Linux alone (see their entries above): a run that doesn't name them skips them.
    scfa_dependency_download(DirectX-Headers)
    scfa_dependency_download(FAudio)
    scfa_dependency_download(dxc-linux)
    scfa_dependency_download(DirectXMath)
    scfa_dependency_download(stb)
    # macOS only.
    scfa_dependency_download(MoltenVK)
    # macOS and Android.
    scfa_dependency_download(dxc-source)
    scfa_dependency_download(dxc-spirv-headers)
    scfa_dependency_download(dxc-spirv-tools)
    scfa_dependency_download(dxc-directx-headers)
    # Android only.
    scfa_dependency_download(libarchive)
    scfa_dependency_download(xz)
  endif()
  if(NOT SCFA_FREETYPE_DIR AND NOT DEFINED ENV{SCFA_FREETYPE_DIR})
    scfa_dependency_download(freetype)
  endif()
  if(NOT SCFA_MSDFGEN_DIR AND NOT DEFINED ENV{SCFA_MSDFGEN_DIR})
    scfa_dependency_download(msdfgen)
  endif()
  scfa_dependency_download(lunasvg)
  scfa_dependency_download(meshoptimizer)
  scfa_dependency_download(exo2)
  if(NOT SCFA_ZSTD_DIR)
    scfa_dependency_download(zstd)
  endif()
  if(NOT DEFINED ENV{SCFA_GTEST_DIR} AND NOT (SCFA_GTEST_DIR AND EXISTS "${SCFA_GTEST_DIR}/CMakeLists.txt"))
    scfa_dependency_download(googletest)
  endif()

  scfa_dependency_patches(zlib-1.2.3 submodule
    zlib_1_2_3_scfa_required.patch)
  # libplum: a router that takes only permanent UPnP leases (error 725) is asked for one (issue #802).
  scfa_dependency_patches(libplum download libplum_0_6_0_scfa_permanent_lease.patch)
  scfa_dependency_patches(libjuice download
    libjuice_1_7_6_scfa_turn_release.patch
    libjuice_1_7_6_scfa_consent_requests.patch
    libjuice_1_7_6_scfa_prefer_direct.patch
    libjuice_1_7_6_scfa_skip_private_relay_pairs.patch)
  scfa_dependency_patches(libdatachannel download
    libdatachannel_0_24_6_scfa_algorithm_include.patch)
  scfa_dependency_patches(SDL3 download
    sdl3_3_4_18_scfa_clipboard_window.patch
    sdl3_3_4_18_scfa_android_background.patch
    sdl3_3_4_18_scfa_leave_own_mode.patch)
  scfa_dependency_patches(lunasvg download
    lunasvg_3_5_0_scfa_blur.patch)
  if(NOT SCFA_FREETYPE_DIR AND NOT DEFINED ENV{SCFA_FREETYPE_DIR})
    scfa_dependency_patches(freetype download
      freetype_2_15_0_scfa_oom.patch)
  endif()
  if(SCFA_DEPENDENCIES_ONLY OR SCFA_DEPENDENCIES_OF_ALL)
    # Not for Windows, as its download above.
    scfa_dependency_patches(FAudio download
      faudio_26_10_scfa_instance_count.patch)
  endif()
endfunction()

# Sets <out> to the names of the dependencies that are missing or out of date.
function(_scfa_missing_dependencies out)
  set(_scfa_only_look TRUE)
  set_property(GLOBAL PROPERTY SCFA_DEPENDENCIES_MISSING "")
  _scfa_dependencies()
  get_property(missing GLOBAL PROPERTY SCFA_DEPENDENCIES_MISSING)
  list(REMOVE_DUPLICATES missing)
  set(${out} "${missing}" PARENT_SCOPE)
endfunction()

# Enters the submodules among the arguments in the repository's configuration. All worktrees share that file, and git
# fails instead of waiting when another process writes it.
function(_scfa_init_submodules)
  set(names ${ARGN})
  list(FILTER names INCLUDE REGEX "^(zlib-1\\.2\\.3|FX11|vulkan|ffmpeg)$")
  _scfa_git("${_scfa_root}" failed rev-parse --git-common-dir)
  if(names AND NOT failed)
    _scfa_git_path(common "${_scfa_root}" "${_scfa_git_output}")
    scfa_wait_for_lock("${common}/scfa-submodules.lock" "a configure")
    list(TRANSFORM names PREPEND "dependencies/")
    _scfa_git("${_scfa_root}" failed submodule init -- ${names}) # `submodule update` below reports what fails here
    scfa_release_locks("${common}/scfa-submodules.lock")
  endif()
endfunction()

# Brings the dependencies of the arguments up to date at the same time, each in a process of its own that runs this
# script.
function(_scfa_dependencies_at_once)
  set(missing ${ARGN})
  if(NOT missing)
    return()
  endif()

  # A `;` or a lone bracket in a path would cut or join the commands, and a process would configure whatever folder this
  # one is in. Then this process does the work alone.
  set(paths "${SCFA_DEPENDENCIES_DIR};${_scfa_dependencies_script};${SCFA_GIT};${CMAKE_COMMAND};end")
  list(LENGTH paths count)
  if(NOT count EQUAL 5)
    return()
  endif()

  set(settings "")
  foreach(name IN ITEMS SCFA_DEPENDENCIES_DIR SCFA_GIT)
    if(DEFINED ${name})
      list(APPEND settings "-D${name}=${${name}}")
    endif()
  endforeach()
  # A folder that this process cannot use is not tried again, and its path could cut the command in two.
  scfa_cache_open(cache)
  if(NOT cache)
    set(cache OFF)
  endif()
  list(APPEND settings "-DSCFA_CACHE_DIR=${cache}")
  set(commands "")
  foreach(name IN LISTS missing)
    # The DirectX SDK is only missing here when no installed one will do.
    list(APPEND commands COMMAND "${CMAKE_COMMAND}" --log-level=NOTICE ${settings} -DSCFA_DXSDK_FORCE_DOWNLOAD=ON
      "-DSCFA_DEPENDENCIES_ONLY=${name}" -DSCFA_DEPENDENCIES_CHILD=ON -P "${_scfa_dependencies_script}")
  endforeach()
  list(JOIN missing ", " names)
  message(STATUS "Dependencies: fetching ${names}")
  # Commands of one execute_process run at the same time, as in a pipe. So each keeps its standard output empty: the
  # next one does not read it, and may be gone.
  set(ENV{SCFA_DEPENDENCIES_PARENT} "${_scfa_lock}")
  execute_process(${commands} RESULTS_VARIABLE results OUTPUT_QUIET ERROR_VARIABLE errors)
  unset(ENV{SCFA_DEPENDENCIES_PARENT})
  set(failed "")
  foreach(name result IN ZIP_LISTS missing results)
    if(NOT result STREQUAL "0")
      list(APPEND failed "${name}")
    endif()
  endforeach()
  if(failed)
    list(JOIN failed ", " failed)
    message(FATAL_ERROR "Dependencies: ${failed} could not be made ready; the others are. Configure again to repeat \
only these.\n${errors}")
  elseif(errors)
    message("${errors}")
  endif()
endfunction()

function(_scfa_update_dependencies)
  # Without this, a process that a configure started would wait below for that configure, which waits for it.
  if("$ENV{SCFA_DEPENDENCIES_PARENT}" STREQUAL _scfa_lock)
    message(FATAL_ERROR "Dependencies: a configure started this process without SCFA_DEPENDENCIES_CHILD")
  endif()
  # Another build folder of this checkout may be configured right now, and what it replaces is gone for a moment: so
  # nobody looks before the lock. It ends with this process, also when an error ends that. Without a lock, where
  # this user cannot write, a look is all that may follow.
  if(NOT EXISTS "${_scfa_downloads}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E make_directory "${_scfa_downloads}" ERROR_QUIET)
  endif()
  execute_process(COMMAND "${CMAKE_COMMAND}" -E touch "${_scfa_lock}" RESULT_VARIABLE closed ERROR_QUIET)
  if(NOT closed)
    scfa_try_lock(other "${_scfa_lock}" "a configure of ${CMAKE_BINARY_DIR}")
    if(other)
      message(STATUS "Dependencies: waiting for ${other}")
      scfa_wait_for_lock("${_scfa_lock}" "a configure of ${CMAKE_BINARY_DIR}")
    endif()
  endif()
  _scfa_missing_dependencies(missing)
  if(missing AND closed)
    list(JOIN missing ", " missing)
    message(FATAL_ERROR "Dependencies: ${missing} must be fetched or updated, and this user cannot write \
${_scfa_lock}. Without that lock another configure could work on the same files.")
  endif()
  if(missing)
    _scfa_init_submodules(${missing})
    _scfa_dependencies_at_once(${missing})
    _scfa_dependencies()
  endif()
  scfa_release_locks("${_scfa_lock}")
endfunction()

# A process that _scfa_dependencies_at_once started never starts others: each copy would start more, without end.
if(SCFA_DEPENDENCIES_CHILD)
  # One that a stopped configure left behind may still be at work on the same dependency.
  scfa_wait_for_lock("${_scfa_downloads}/${SCFA_DEPENDENCIES_ONLY}.lock" "a configure")
  _scfa_dependencies()
else()
  _scfa_update_dependencies()
endif()
