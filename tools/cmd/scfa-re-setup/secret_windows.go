//go:build windows

package main

import (
	"errors"
	"unsafe"

	"golang.org/x/sys/windows"
)

// sealSecret seals text as the game does on Windows (src/platform/windows/SecretStoreWindows.cpp): DPAPI for this
// user, with a description and no extra entropy, so the game opens what setup writes.
func sealSecret(plain, description string) ([]byte, error) {
	if plain == "" {
		return nil, errors.New("nothing to seal")
	}
	desc, err := windows.UTF16PtrFromString(description)
	if err != nil {
		return nil, err
	}
	data := []byte(plain)
	in := windows.DataBlob{Size: uint32(len(data)), Data: &data[0]}
	var out windows.DataBlob
	if err := windows.CryptProtectData(&in, desc, nil, 0, nil, 0, &out); err != nil {
		return nil, err
	}
	defer windows.LocalFree(windows.Handle(unsafe.Pointer(out.Data)))
	return append([]byte(nil), unsafe.Slice(out.Data, out.Size)...), nil
}

func openSecret(sealed []byte) (string, error) {
	if len(sealed) == 0 {
		return "", errors.New("nothing to open")
	}
	in := windows.DataBlob{Size: uint32(len(sealed)), Data: &sealed[0]}
	var out windows.DataBlob
	if err := windows.CryptUnprotectData(&in, nil, nil, 0, nil, 0, &out); err != nil {
		return "", err
	}
	defer windows.LocalFree(windows.Handle(unsafe.Pointer(out.Data)))
	return string(unsafe.Slice(out.Data, out.Size)), nil
}
