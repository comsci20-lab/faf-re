package main

import (
	"crypto/ed25519"
	"flag"
	"fmt"
	"log"
	"os"

	"faf-main/tools/opsig"
)

// keygen makes an operator's key pair: the private key into a file only its owner reads, the public key printed for
// the master (control-service keygen --out operator.key).
func keygen(args []string) {
	fs := flag.NewFlagSet("keygen", flag.ExitOnError)
	out := fs.String("out", "operator.key", "where to write the private key (PEM); an existing file is kept")
	show := fs.Bool("public", false, "print the public key of the existing --out file instead")
	_ = fs.Parse(args)
	if *show {
		k, err := opsig.LoadPrivate(*out)
		if err != nil {
			log.Fatal(err)
		}
		pub := k.Public().(ed25519.PublicKey)
		fmt.Printf("public key: %s\nkey id:     %s\n", opsig.FormatPublic(pub), opsig.KeyID(pub))
		return
	}
	priv, pemBytes, err := opsig.Generate()
	if err != nil {
		log.Fatal(err)
	}
	f, err := os.OpenFile(*out, os.O_WRONLY|os.O_CREATE|os.O_EXCL, 0o600)
	if err != nil {
		log.Fatalf("%v (an existing key is never overwritten)", err)
	}
	if _, err := f.Write(pemBytes); err != nil {
		log.Fatal(err)
	}
	if err := f.Close(); err != nil {
		log.Fatal(err)
	}
	pub := priv.Public().(ed25519.PublicKey)
	fmt.Printf("private key written to %s (keep it; it never leaves this machine)\npublic key: %s\nkey id:     %s\n",
		*out, opsig.FormatPublic(pub), opsig.KeyID(pub))
}
