package seat

import (
	"encoding/binary"
	"os"
	"testing"
	"unicode/utf16"
)

// vblock builds one VS_VERSIONINFO node: a text value when text is set, else value as binary bytes.
func vblock(key string, text *string, value []byte, children ...[]byte) []byte {
	pad := func(b []byte) []byte {
		for len(b)%4 != 0 {
			b = append(b, 0)
		}
		return b
	}
	wide := func(s string) []byte {
		var out []byte
		for _, c := range append(utf16.Encode([]rune(s)), 0) {
			out = binary.LittleEndian.AppendUint16(out, c)
		}
		return out
	}
	b := make([]byte, 6)
	b = pad(append(b, wide(key)...))
	valueLength, kind := len(value), uint16(0)
	if text != nil {
		w := wide(*text)
		valueLength, kind = len(w)/2, 1
		b = append(b, w...)
	} else {
		b = append(b, value...)
	}
	for _, c := range children {
		b = append(pad(b), c...)
	}
	binary.LittleEndian.PutUint16(b, uint16(len(b)))
	binary.LittleEndian.PutUint16(b[2:], uint16(valueLength))
	binary.LittleEndian.PutUint16(b[4:], kind)
	return b
}

func str(s string) *string { return &s }

// versionInfo is a version resource like MohoVersion.rc's.
func versionInfo(values map[string]string) []byte {
	var strs [][]byte
	for _, k := range []string{"ProductName", "FileVersion", "ScfaOutsideLaunch"} {
		if v, ok := values[k]; ok {
			strs = append(strs, vblock(k, str(v), nil))
		}
	}
	table := vblock("040904b0", nil, nil, strs...)
	sfi := vblock("StringFileInfo", nil, nil, table)
	binary.LittleEndian.PutUint16(sfi[4:], 1)
	fixed := make([]byte, 52) // VS_FIXEDFILEINFO
	binary.LittleEndian.PutUint32(fixed, 0xFEEF04BD)
	return vblock("VS_VERSION_INFO", nil, fixed, sfi)
}

// rsrcWith is a resource section at rva holding one RT_VERSION resource.
func rsrcWith(rva uint32, version []byte) []byte {
	dir := func(id, offset uint32) []byte {
		b := make([]byte, 24)
		binary.LittleEndian.PutUint16(b[14:], 1) // one id entry
		binary.LittleEndian.PutUint32(b[16:], id)
		binary.LittleEndian.PutUint32(b[20:], offset)
		return b
	}
	var b []byte
	b = append(b, dir(rtVersion, 0x80000000|0x18)...) // type -> name directory at 0x18
	b = append(b, dir(1, 0x80000000|0x30)...)         // name -> language directory at 0x30
	b = append(b, dir(0x409, 0x48)...)                // language -> data entry at 0x48
	entry := make([]byte, 16)
	binary.LittleEndian.PutUint32(entry, rva+0x58)
	binary.LittleEndian.PutUint32(entry[4:], uint32(len(version)))
	b = append(b, entry...)
	return append(b, version...)
}

func TestVersionResourceStrings(t *testing.T) {
	const rva = 0x5000
	for _, tc := range []struct {
		values map[string]string
		launch bool
	}{
		{map[string]string{"ProductName": "scfa-re", "FileVersion": "7104a74", "ScfaOutsideLaunch": "handoff-signed"}, true},
		{map[string]string{"ProductName": "scfa-re", "ScfaOutsideLaunch": "native-signed"}, false},
		{map[string]string{"ProductName": "Supreme Commander Forged Alliance", "FileVersion": "1, 5, 0, 1"}, false},
	} {
		block, err := versionResource(rsrcWith(rva, versionInfo(tc.values)), rva)
		if err != nil || block == nil {
			t.Fatalf("%v: no version resource (%v)", tc.values, err)
		}
		got, err := versionStrings(block)
		if err != nil {
			t.Fatal(err)
		}
		for k, v := range tc.values {
			if got[k] != v {
				t.Errorf("%s = %q, want %q (all: %v)", k, got[k], v, got)
			}
		}
		if (got["ScfaOutsideLaunch"] == handoffMark) != tc.launch {
			t.Errorf("%v: handoff %v", tc.values, !tc.launch)
		}
	}
	// A section without RT_VERSION has no strings, and no error.
	empty := make([]byte, 16)
	if block, err := versionResource(empty, rva); err != nil || block != nil {
		t.Fatalf("empty section: %v %v", block, err)
	}
	if _, err := ExeLaunch("no such file.exe"); err == nil {
		t.Fatal("a missing exe has a launch")
	}
}

// SCFA_TEST_EXE=<one of our exes> checks a real build's version resource (reads the file only).
func TestExeLaunchOfRealBuild(t *testing.T) {
	exe := os.Getenv("SCFA_TEST_EXE")
	if exe == "" {
		t.Skip("set SCFA_TEST_EXE to an exe to read its version resource")
	}
	values, err := ExeVersionStrings(exe)
	if err != nil {
		t.Fatal(err)
	}
	launch, _ := ExeLaunch(exe)
	t.Logf("%s: ProductName %q, ScfaOutsideLaunch %q -> %s", exe, values["ProductName"], values["ScfaOutsideLaunch"], launch)
}
