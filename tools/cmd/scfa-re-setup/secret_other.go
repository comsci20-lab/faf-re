//go:build !windows

package main

import (
	"errors"
	"strings"
)

// secretMarker is the game's POSIX format (src/platform/posix/SecretStorePosix.cpp): the text behind a marker line,
// kept to this user by the file's owner-only permissions.
const secretMarker = "faf-re secret v1 (file permissions only)\n"

func sealSecret(plain, description string) ([]byte, error) {
	if plain == "" {
		return nil, errors.New("nothing to seal")
	}
	return []byte(secretMarker + plain), nil
}

func openSecret(sealed []byte) (string, error) {
	s := string(sealed)
	if !strings.HasPrefix(s, secretMarker) {
		return "", errors.New("not a secret the game kept")
	}
	return strings.TrimPrefix(s, secretMarker), nil
}
