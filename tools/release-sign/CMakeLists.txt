# scfa-release-sign (issue #648): the release workflow signs release.json with it, through the same code and key the
# game and scfa-re-setup check the signature with (src/update/ReleaseSigning.h).

add_executable(scfa_release_sign ReleaseSign.cpp)
scfa_ours(scfa_release_sign)
target_link_libraries(scfa_release_sign PRIVATE scfa_update scfa_codegen)
# The key comes from an environment variable, read with plain getenv.
if(SCFA_PLATFORM_WINDOWS)
  target_compile_definitions(scfa_release_sign PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
set_target_properties(scfa_release_sign PROPERTIES OUTPUT_NAME "scfa-release-sign" FOLDER "tools")
