package seat

import (
	"debug/pe"
	"encoding/binary"
	"errors"
	"fmt"
	"strings"
	"unicode/utf16"
)

// How a seat's game is started (Config.Launch).
const (
	// LaunchGpgNet: `/gpgnet 127.0.0.1:<port>`, the seat (or an ICE adapter) its launcher link. The original
	// ForgedAlliance.exe, fakegame, and builds of ours from before the handoff.
	LaunchGpgNet = "gpgnet"
	// LaunchHandoff: `/scfahandoff 127.0.0.1:<port> <nonce>` and the run's stand-in FAF lobby (handoff.go). Our
	// engine since it dropped GPGNet (docs/network/LAUNCHER_HANDOFF.md).
	LaunchHandoff = "handoff"
)

// handoffMark is our exe's version resource value for a build that takes a handoff (src/moho/app/MohoVersion.rc
// ScfaOutsideLaunch; docs/network/LAUNCHER_HANDOFF.md). Builds before it say "native-signed" (GPGNet with /nativenet) or
// nothing. Since the legacy launch, such a build also takes /gpgnet for the featured mods ScfaLegacyGpgNet lists
// (docs/network/LEGACY_GPGNET.md): a scenario asks for that with launch: gpgnet.
const handoffMark = "handoff-signed"

// ExeLaunch reads from an exe's version resource how it is started, as a FAF client tells our exe from the original
// (docs/network/LAUNCHER_NATIVE_NETWORK.md, "Telling our exe from the original"): LaunchHandoff when its ScfaOutsideLaunch
// is handoff-signed, else LaunchGpgNet. An error means the file couldn't be read as a Windows exe (missing, or a
// Linux build): name the launch in the scenario then.
func ExeLaunch(path string) (string, error) {
	values, err := ExeVersionStrings(path)
	if err != nil {
		return "", err
	}
	if values["ScfaOutsideLaunch"] == handoffMark {
		return LaunchHandoff, nil
	}
	return LaunchGpgNet, nil
}

// ExeVersionStrings is the StringFileInfo of an exe's version resource (every string table merged); empty when it
// has none.
func ExeVersionStrings(path string) (map[string]string, error) {
	f, err := pe.Open(path)
	if err != nil {
		return nil, err
	}
	defer f.Close()
	sec := f.Section(".rsrc")
	if sec == nil {
		return map[string]string{}, nil
	}
	data, err := sec.Data()
	if err != nil {
		return nil, err
	}
	block, err := versionResource(data, sec.VirtualAddress)
	if err != nil || block == nil {
		return map[string]string{}, err
	}
	return versionStrings(block)
}

const rtVersion = 16

// versionResource finds RT_VERSION's first entry in a resource section and returns its bytes; nil when it has none.
func versionResource(rsrc []byte, rva uint32) ([]byte, error) {
	entries := func(at uint32) ([][2]uint32, error) {
		if int(at)+16 > len(rsrc) {
			return nil, errors.New("resource directory out of the section")
		}
		named := binary.LittleEndian.Uint16(rsrc[at+12:])
		ids := binary.LittleEndian.Uint16(rsrc[at+14:])
		var out [][2]uint32
		for i := uint32(0); i < uint32(named)+uint32(ids); i++ {
			e := at + 16 + i*8
			if int(e)+8 > len(rsrc) {
				return nil, errors.New("resource entry out of the section")
			}
			out = append(out, [2]uint32{binary.LittleEndian.Uint32(rsrc[e:]), binary.LittleEndian.Uint32(rsrc[e+4:])})
		}
		return out, nil
	}
	top, err := entries(0)
	if err != nil {
		return nil, err
	}
	for _, t := range top {
		if t[0] != rtVersion || t[1]&0x80000000 == 0 {
			continue
		}
		next := t[1] & 0x7FFFFFFF
		// Two more levels (name, language); the first of each.
		for level := 0; level < 2; level++ {
			list, err := entries(next)
			if err != nil {
				return nil, err
			}
			if len(list) == 0 {
				return nil, nil
			}
			next = list[0][1]
			if level == 0 && next&0x80000000 == 0 {
				return nil, errors.New("RT_VERSION's name entry is not a directory")
			}
			next &= 0x7FFFFFFF
		}
		// IMAGE_RESOURCE_DATA_ENTRY: the data's RVA and size.
		if int(next)+8 > len(rsrc) {
			return nil, errors.New("resource data entry out of the section")
		}
		at := binary.LittleEndian.Uint32(rsrc[next:])
		size := binary.LittleEndian.Uint32(rsrc[next+4:])
		if at < rva || int(at-rva)+int(size) > len(rsrc) {
			return nil, errors.New("the version resource lies outside the resource section")
		}
		return rsrc[at-rva : at-rva+size], nil
	}
	return nil, nil
}

// versionBlock is one node of a VS_VERSIONINFO tree: wLength, wValueLength, wType, the key, the value, children.
type versionBlock struct {
	key      string
	text     string // a string value (wType 1)
	children []versionBlock
}

func align4(n int) int { return (n + 3) &^ 3 }

func readBlock(b []byte) (versionBlock, int, error) {
	if len(b) < 6 {
		return versionBlock{}, 0, errors.New("a version block too short")
	}
	length := int(binary.LittleEndian.Uint16(b))
	valueLength := int(binary.LittleEndian.Uint16(b[2:]))
	textValue := binary.LittleEndian.Uint16(b[4:]) == 1
	if length < 6 || length > len(b) {
		return versionBlock{}, 0, fmt.Errorf("a version block of %d bytes in %d", length, len(b))
	}
	b = b[:length]
	at := 6
	var key []uint16
	for ; at+1 < len(b); at += 2 {
		c := binary.LittleEndian.Uint16(b[at:])
		if c == 0 {
			at += 2
			break
		}
		key = append(key, c)
	}
	node := versionBlock{key: string(utf16.Decode(key))}
	at = align4(at)
	valueBytes := valueLength
	if textValue {
		valueBytes = valueLength * 2 // counted in WCHARs
	}
	if valueBytes > 0 && at < len(b) {
		end := min(at+valueBytes, len(b))
		if textValue {
			var text []uint16
			for i := at; i+1 < end; i += 2 {
				c := binary.LittleEndian.Uint16(b[i:])
				if c == 0 {
					break
				}
				text = append(text, c)
			}
			node.text = string(utf16.Decode(text))
		}
		at = align4(end)
	}
	for at < len(b) {
		child, used, err := readBlock(b[at:])
		if err != nil {
			return node, length, err
		}
		node.children = append(node.children, child)
		at = align4(at + used)
	}
	return node, length, nil
}

// versionStrings is every String under StringFileInfo's tables.
func versionStrings(data []byte) (map[string]string, error) {
	root, _, err := readBlock(data)
	if err != nil {
		return nil, err
	}
	if root.key != "VS_VERSION_INFO" {
		return nil, fmt.Errorf("the version resource starts with %q", root.key)
	}
	out := map[string]string{}
	for _, info := range root.children {
		if !strings.EqualFold(info.key, "StringFileInfo") {
			continue
		}
		for _, table := range info.children {
			for _, s := range table.children {
				out[s.key] = s.text
			}
		}
	}
	return out, nil
}
