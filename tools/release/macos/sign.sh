#!/bin/bash
# Signs the Mac app with the project's Developer ID, lets Apple check it (notarization), and packs it again. macOS then
# opens it like any app of a known developer. Apple's steps:
# https://developer.apple.com/documentation/security/customizing-the-notarization-workflow
#
#   tools/release/macos/sign.sh <app> <zip>
#
# From the environment, all of them needed (tools/release/README.md, "The Mac app"):
#   SCFA_MACOS_CERTIFICATE_BASE64    the certificate "Developer ID Application" with its key, a .p12 file as base64
#   SCFA_MACOS_CERTIFICATE_PASSWORD  the password of that file
#   SCFA_MACOS_NOTARY_KEY_BASE64     a team key of App Store Connect, the .p8 file as base64
#   SCFA_MACOS_NOTARY_KEY_ID         its ID
#   SCFA_MACOS_NOTARY_ISSUER         its issuer ID
set -euo pipefail
usage="usage: sign.sh <app> <zip>"
app=${1:?$usage}
zip=${2:?$usage}
lacks="is not set: tools/release/README.md, \"The Mac app\""
certificate=${SCFA_MACOS_CERTIFICATE_BASE64:?$lacks}
certificate_password=${SCFA_MACOS_CERTIFICATE_PASSWORD:?$lacks}
notary_key=${SCFA_MACOS_NOTARY_KEY_BASE64:?$lacks}
notary_id=${SCFA_MACOS_NOTARY_KEY_ID:?$lacks}
notary_issuer=${SCFA_MACOS_NOTARY_ISSUER:?$lacks}

umask 077
work=$(mktemp -d)
keychain=$work/sign.keychain-db
before=() # the keychains that this user has
list=$(security list-keychains -d user)
while IFS= read -r one; do
  one=${one#*\"}
  one=${one%\"*}
  [ -z "$one" ] || before+=("$one")
done <<< "$list"
tidy() {
  security list-keychains -d user -s ${before[@]+"${before[@]}"}
  security delete-keychain "$keychain" 2> /dev/null || rm -f "$keychain"
  rm -rf "$work"
}
trap tidy EXIT

password=$(uuidgen) # of the keychain, which lives as long as this script
base64 --decode <<< "$certificate" > "$work/certificate.p12"
base64 --decode <<< "$notary_key" > "$work/notary.p8"
security create-keychain -p "$password" "$keychain"
security set-keychain-settings "$keychain" # it stays open
security unlock-keychain -p "$password" "$keychain"
security import "$work/certificate.p12" -f pkcs12 -P "$certificate_password" -T /usr/bin/codesign -k "$keychain"
security set-key-partition-list -S apple-tool:,apple: -s -k "$password" "$keychain" > /dev/null
security list-keychains -d user -s "$keychain" ${before[@]+"${before[@]}"} # codesign looks here for Apple's certificates
identities=$(security find-identity -v -p codesigning "$keychain")
identity=$(awk '/"Developer ID Application: / { print $2; exit }' <<< "$identities")
if [ -z "$identity" ]; then
  echo "sign.sh: the certificate is no valid \"Developer ID Application\"" >&2
  exit 1
fi

# As cmake/ScfaMacosApp.cmake signs it: the programs and libraries, then the app with its data.
codesign --force --deep --options runtime --timestamp --keychain "$keychain" --sign "$identity" "$app"
codesign --verify --deep --strict "$app"
ditto -c -k --keepParent "$app" "$work/app.zip"
notary=(--key "$work/notary.p8" --key-id "$notary_id" --issuer "$notary_issuer")
answer=$(xcrun notarytool submit "$work/app.zip" "${notary[@]}" --wait --output-format json)
status=$(plutil -extract status raw -o - - <<< "$answer")
if [ "$status" != Accepted ]; then
  id=$(plutil -extract id raw -o - - <<< "$answer")
  echo "sign.sh: Apple did not accept the app ($status). Its reasons:" >&2
  xcrun notarytool log "$id" "${notary[@]}" >&2
  exit 1
fi
xcrun stapler staple "$app" # so that macOS finds Apple's answer without a network
xcrun stapler validate "$app"
spctl --assess --type execute "$app" # as macOS decides when somebody opens it
rm -f "$zip"
ditto -c -k --keepParent "$app" "$zip"
echo "sign.sh: signed with the Developer ID and checked by Apple"
