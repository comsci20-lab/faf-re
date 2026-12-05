// Package releasesig checks the signature of a release's release.json (tools/release/release_manifest.py).
//
// The release workflow signs release.json with the project's Ed25519 key (the RELEASE_SIGNING_KEY secret, through
// tools/cmd/release-sign) and publishes the 64-byte signature as release.json.sig. scfa-re-setup and the game install
// a release by themselves only when the signature checks against PublicKeyHex; the game has the same key in
// src/moho/app/ReleaseSigning.h. tools/release/release-signing.pub.pem is the same key as a PEM file, and the tests
// check that all three agree.
package releasesig

import (
	"crypto/ed25519"
	"crypto/x509"
	"encoding/hex"
	"encoding/pem"
	"errors"
	"fmt"
)

// PublicKeyHex is the release signing key's public half, as 32 bytes in hex.
const PublicKeyHex = "1b07b6dd80f0ea08367dd595f61a6439b692c2e70869b551e883309067443f3c"

// PublicKey is PublicKeyHex decoded.
func PublicKey() ed25519.PublicKey {
	key, err := hex.DecodeString(PublicKeyHex)
	if err != nil || len(key) != ed25519.PublicKeySize {
		panic("releasesig: PublicKeyHex is not an Ed25519 public key")
	}
	return ed25519.PublicKey(key)
}

// Verify reports whether sig is the release key's signature of data.
func Verify(data, sig []byte) error {
	return VerifyWith(PublicKey(), data, sig)
}

// VerifyWith checks sig against another public key (a test's own).
func VerifyWith(key ed25519.PublicKey, data, sig []byte) error {
	if len(sig) != ed25519.SignatureSize {
		return fmt.Errorf("the signature has %d bytes, not %d", len(sig), ed25519.SignatureSize)
	}
	if !ed25519.Verify(key, data, sig) {
		return errors.New("the signature doesn't match the release key")
	}
	return nil
}

// ParsePrivateKey reads a PKCS #8 PEM Ed25519 private key, as `openssl genpkey -algorithm ed25519` writes it.
func ParsePrivateKey(text []byte) (ed25519.PrivateKey, error) {
	block, _ := pem.Decode(text)
	if block == nil {
		return nil, errors.New("no PEM block in the key")
	}
	key, err := x509.ParsePKCS8PrivateKey(block.Bytes)
	if err != nil {
		return nil, err
	}
	private, ok := key.(ed25519.PrivateKey)
	if !ok {
		return nil, fmt.Errorf("the key is a %T, not Ed25519", key)
	}
	return private, nil
}

// ParsePublicKey reads a PEM Ed25519 public key (tools/release/release-signing.pub.pem).
func ParsePublicKey(text []byte) (ed25519.PublicKey, error) {
	block, _ := pem.Decode(text)
	if block == nil {
		return nil, errors.New("no PEM block in the key")
	}
	key, err := x509.ParsePKIXPublicKey(block.Bytes)
	if err != nil {
		return nil, err
	}
	public, ok := key.(ed25519.PublicKey)
	if !ok {
		return nil, fmt.Errorf("the key is a %T, not Ed25519", key)
	}
	return public, nil
}
