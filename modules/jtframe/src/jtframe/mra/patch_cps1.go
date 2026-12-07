/* SPDX-License-Identifier: GPL-3.0-or-later */

package mra

import (
	"archive/zip"
	"crypto/sha256"
	"encoding/binary"
	"fmt"
	"os"
	"path/filepath"
	"slices"
	"strings"

	"jotego/jtframe/xmlnode"
)

type cps1Layout struct {
	archives    string
	parts       *xmlnode.XMLNode
	members     []MameROM
	size        int
	fingerprint string
}

type cps1Profile struct {
	Fingerprint string
	Hooks       []struct {
		Address, Length *int
		Sha256, Symbol  string
	}
}

func cps1_rom_layout(parsed ParsedMachine, cfg Mame2MRA) (cps1Layout, error) {
	var layout cps1Layout
	const region = "maincpu"
	rom := rom_by_index(parsed.mra_xml, "0")
	if rom == nil || len(cfg.ROM.Order) == 0 || cfg.ROM.Order[0] != region || len(cfg.Header.Embed) != 0 {
		return layout, fmt.Errorf("expected maincpu at the start of ROM 0")
	}
	reg := find_region_cfg(parsed.machine, region, cfg)
	roms, err := reg.extract_region(parsed.machine.Rom, cfg.ROM.Remove)
	if err != nil {
		return layout, err
	}
	roms = apply_sort(reg, roms, parsed.machine.Name)
	parts, err := make_region_parts(region, reg, roms, parsed.machine, cfg)
	if err != nil {
		return layout, err
	}
	if len(roms) == 0 || reg.start != 0 || parts.length <= 0 || parts.length&1 != 0 || parts.length > 0x400000 || reg.Mirror {
		return layout, fmt.Errorf("unsupported maincpu layout")
	}
	// Match the emitted stream, including the order of the byte lanes. The
	// exact CPU input bytes also depend on the MAME identity of each member.
	var emitted []*xmlnode.XMLNode
	for _, child := range rom.GetChildren() {
		if !child.IsComment() {
			emitted = append(emitted, child)
		}
	}
	nodes := parts.node.GetChildren()
	if len(emitted) < len(nodes)+1 || len(rawdata2bytes(emitted[0].GetText())) != 64 {
		return layout, fmt.Errorf("stock MRA header or maincpu parts are missing")
	}
	for i, node := range nodes {
		if !slices.Equal(strings.Fields(node.Dump()), strings.Fields(emitted[i+1].Dump())) {
			return layout, fmt.Errorf("stock MRA maincpu part %d layout mismatch", i)
		}
	}
	digest := sha256.New()
	fmt.Fprintln(digest, parts.node.Dump())
	for _, part := range roms {
		fmt.Fprintf(digest, "%s %s %06x %s\n", part.Name, part.Crc, part.Size, part.Sha1)
	}
	return cps1Layout{
		archives: rom.GetAttr("zip"), parts: &parts.node, members: roms,
		size: parts.length, fingerprint: fmt.Sprintf("%x", digest.Sum(nil)),
	}, nil
}

func (layout cps1Layout) unpack(rom_path string) ([]byte, error) {
	var archives []*zip.ReadCloser
	files := make(map[string]*zip.File)
	for _, name := range strings.Split(layout.archives, "|") {
		archive, err := zip.OpenReader(filepath.Join(rom_path, name))
		if err != nil {
			continue // split and merged ROM collections can have different ZIPs
		}
		defer archive.Close()
		archives = append(archives, archive)
		for _, entry := range archive.File {
			crc := fmt.Sprintf("%08x", entry.CRC32)
			if files[crc] == nil {
				files[crc] = entry
			}
		}
	}
	for _, part := range layout.members {
		if _, err := read_patch_member(files[part.Crc], part.Size, part.Crc, part.Sha1); err != nil {
			return nil, fmt.Errorf("verify maincpu member %s in %s: %w", part.Name, layout.archives, err)
		}
	}
	stock := make([]byte, 0, layout.size)
	if err := parts2rom(archives, layout.parts, &stock); err != nil {
		return nil, err
	}
	if len(stock) != layout.size {
		return nil, fmt.Errorf("expected %d assembled maincpu bytes, got %d", layout.size, len(stock))
	}
	// ROM 0 contains low byte first, unlike the words fetched by the CPU.
	for i := 0; i < len(stock); i += 2 {
		stock[i], stock[i+1] = stock[i+1], stock[i]
	}
	return stock, nil
}

func (args *Args) generate_cps1_sources(source patchSource, machines []ParsedMachine) error {
	for _, parsed := range machines {
		if parsed.err != nil || parsed.mra_xml == nil {
			continue
		}
		setname := parsed.machine.Name
		path := filepath.Join(source.Profiles, setname+".toml")
		input, err := os.Open(path)
		if os.IsNotExist(err) {
			continue
		}
		if err != nil {
			return err
		}
		var profile cps1Profile
		err = decode_toml_exact(input, &profile)
		input.Close()
		if err != nil {
			return fmt.Errorf("%s: %w", path, err)
		}
		if err := args.generate_cps1_profile(source, parsed, profile); err != nil {
			return fmt.Errorf("%s: %w", setname, err)
		}
	}
	return nil
}

func (args *Args) generate_cps1_profile(source patchSource, parsed ParsedMachine, profile cps1Profile) error {
	setname := parsed.machine.Name
	layout, err := cps1_rom_layout(parsed, args.mra_cfg)
	if err != nil {
		return err
	}
	if profile.Fingerprint != layout.fingerprint {
		return fmt.Errorf("stock program fingerprint has changed to %s", layout.fingerprint)
	}
	if err := source.validate_variant(parsed.mra_xml); err != nil {
		return err
	}
	stock, err := layout.unpack(args.Rom_path)
	if err != nil {
		return err
	}
	code, symbols, err := assemble_score_code(source, setname)
	if err != nil {
		return err
	}
	if len(profile.Hooks) == 0 {
		return fmt.Errorf("expected at least one ROM hook")
	}
	var patches []ROMPatch
	for _, hook := range profile.Hooks {
		if hook.Address == nil || hook.Length == nil {
			return fmt.Errorf("hook %q needs an address and length", hook.Symbol)
		}
		address, length := *hook.Address, *hook.Length
		original := patch_slice(stock, address, length)
		if address&1 != 0 || length < 6 || length&1 != 0 || !verify_patch_hash(original, hook.Sha256) {
			return fmt.Errorf("invalid hook range or opcode hash mismatch at %#x", address)
		}
		target, err := score_entry_address(code, symbols, hook.Symbol)
		if err != nil {
			return err
		}
		data := make([]byte, length)
		binary.BigEndian.PutUint16(data, 0x4ef9) // JMP absolute long
		binary.BigEndian.PutUint32(data[2:], uint32(target))
		for offset := 6; offset < length; offset += 2 {
			binary.BigEndian.PutUint16(data[offset:], 0x4e71) // NOP
		}
		var bytes []string
		for i := 0; i < length; i += 2 {
			for _, lane := range []int{1, 0} {
				if data[i+lane] == original[i+lane] {
					bytes = append(bytes, "??")
				} else {
					bytes = append(bytes, fmt.Sprintf("%02x", data[i+lane]))
				}
			}
		}
		patches = append(patches, ROMPatch{
			Selectable: Selectable{Setname: setname}, Altversion: source.Altversion,
			Offset: address, Data: strings.Join(bytes, " "),
		})
	}
	slices.SortFunc(patches, func(a, b ROMPatch) int { return a.Offset - b.Offset })
	end := 0
	for _, patch := range patches {
		if patch.Offset < end {
			return fmt.Errorf("overlapping ROM hook at %#x", patch.Offset)
		}
		end = patch.Offset + len(strings.Fields(patch.Data))
	}
	return source.write_assets(setname, layout.fingerprint, code, patches)
}
