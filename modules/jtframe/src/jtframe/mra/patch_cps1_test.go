/* SPDX-License-Identifier: GPL-3.0-or-later */

package mra

import (
	"bytes"
	"testing"
)

func TestPang3HookEncoding(t *testing.T) {
	const address = 0x7fffe
	jump := []byte{0x4e, 0xf9, 0x00, 0x50, 0x00, 0x00, 0x4e, 0x71}
	code := bytes.Clone(jump)
	pang3_transform_hook(code, address, true)
	want := []byte{0x4e, 0xf9, 0x00, 0x80, 0x00, 0x88, 0x4e, 0x82}
	if !bytes.Equal(code, want) {
		t.Fatalf("encoded hook %x, want %x", code, want)
	}
	pang3_transform_hook(code, address, false)
	if !bytes.Equal(code, jump) {
		t.Fatalf("decoded hook %x, want %x", code, jump)
	}
}
