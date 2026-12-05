package releasesig

import (
	"crypto/ed25519"
	"encoding/hex"
	"os"
	"path/filepath"
	"regexp"
	"testing"
)

// The PEM file, the Go constant and the game's C++ constant are one key.
func TestKeysAgree(t *testing.T) {
	text, err := os.ReadFile(filepath.Join("..", "release", "release-signing.pub.pem"))
	if err != nil {
		t.Fatal(err)
	}
	pem, err := ParsePublicKey(text)
	if err != nil {
		t.Fatal(err)
	}
	if !pem.Equal(PublicKey()) {
		t.Fatalf("release-signing.pub.pem is %x, PublicKeyHex %s", []byte(pem), PublicKeyHex)
	}
	header, err := os.ReadFile(filepath.Join("..", "..", "src", "moho", "app", "ReleaseSigning.h"))
	if err != nil {
		t.Fatal(err)
	}
	bytes := regexp.MustCompile(`0x([0-9a-fA-F]{2})`).FindAllSubmatch(header, -1)
	var got []byte
	for _, b := range bytes {
		v, _ := hex.DecodeString(string(b[1]))
		got = append(got, v...)
	}
	if hex.EncodeToString(got) != PublicKeyHex {
		t.Fatalf("ReleaseSigning.h holds %x, PublicKeyHex %s", got, PublicKeyHex)
	}
}

func TestVerify(t *testing.T) {
	public, private, err := ed25519.GenerateKey(nil)
	if err != nil {
		t.Fatal(err)
	}
	data := []byte(`{"tag":"2026.11.016"}`)
	sig := ed25519.Sign(private, data)
	if err := VerifyWith(public, data, sig); err != nil {
		t.Fatalf("a good signature failed: %v", err)
	}
	if err := VerifyWith(public, append([]byte{}, append(data, ' ')...), sig); err == nil {
		t.Fatal("a changed file passed")
	}
	if err := VerifyWith(public, data, sig[:10]); err == nil {
		t.Fatal("a short signature passed")
	}
	if err := Verify(data, sig); err == nil {
		t.Fatal("another key's signature passed the release key")
	}
}
