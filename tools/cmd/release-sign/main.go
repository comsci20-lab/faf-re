// release-sign signs a release's release.json with the project's Ed25519 key, and checks the signature.
//
//	RELEASE_SIGNING_KEY=<PEM> release-sign -in zips/release.json -out zips/release.json.sig
//	release-sign -verify -in zips/release.json -sig zips/release.json.sig
//
// The key comes from the environment variable named by -key-env (the release workflow's secret), never from a
// file in the repository. -verify checks against the key compiled into tools/releasesig, as setup and the game do;
// a signature that doesn't check is an error, so the workflow stops before it publishes a bad one.
package main

import (
	"crypto/ed25519"
	"flag"
	"fmt"
	"os"

	"faf-main/tools/releasesig"
)

func main() {
	in := flag.String("in", "", "the file to sign or check")
	out := flag.String("out", "", "where to write the 64-byte signature")
	sigPath := flag.String("sig", "", "with -verify: the signature to check")
	keyEnv := flag.String("key-env", "RELEASE_SIGNING_KEY", "the environment variable holding the PEM private key")
	verify := flag.Bool("verify", false, "check -sig against the release key instead of signing")
	flag.Parse()
	if *in == "" {
		fail("-in is required")
	}
	data, err := os.ReadFile(*in)
	if err != nil {
		fail("%v", err)
	}
	if *verify {
		sig, err := os.ReadFile(*sigPath)
		if err != nil {
			fail("%v", err)
		}
		if err := releasesig.Verify(data, sig); err != nil {
			fail("%s: %v", *in, err)
		}
		fmt.Printf("%s: the signature checks against the release key\n", *in)
		return
	}
	if *out == "" {
		fail("-out is required")
	}
	text := os.Getenv(*keyEnv)
	if text == "" {
		fail("%s is empty", *keyEnv)
	}
	key, err := releasesig.ParsePrivateKey([]byte(text))
	if err != nil {
		fail("the key in %s: %v", *keyEnv, err)
	}
	if !key.Public().(ed25519.PublicKey).Equal(releasesig.PublicKey()) {
		fail("the key in %s isn't the release key compiled into setup and the game", *keyEnv)
	}
	sig := ed25519.Sign(key, data)
	if err := os.WriteFile(*out, sig, 0o644); err != nil {
		fail("%v", err)
	}
	fmt.Printf("%s: signed into %s\n", *in, *out)
}

func fail(format string, args ...any) {
	fmt.Fprintf(os.Stderr, "release-sign: "+format+"\n", args...)
	os.Exit(1)
}
