/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -- compulsory for this file; see LICENSE-SCOPE.md. The rest of the repository is MIT. */
/*
 * function_finder.h — 68K function boundary detection interface.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "rom_parser.h"
#include "game_config.h"

typedef struct {
    uint32_t addr;
    /* Bitset describing why this address is present.  Keeping provenance on
     * the entry (rather than only in log counters) lets the finder report how
     * much of an explicit TOML function list it can reproduce on its own.
     * Multiple bits are expected: an address may be both a configured root
     * and independently rediscovered by a direct call/table edge. */
    uint32_t evidence;
} FunctionEntry;

enum {
    FUNC_EVIDENCE_VECTOR = 1u << 0,
    FUNC_EVIDENCE_CONFIG = 1u << 1,
    FUNC_EVIDENCE_AUTO   = 1u << 2,
    FUNC_EVIDENCE_LATE   = 1u << 3,
};

typedef struct {
    FunctionEntry *entries;
    int            count;
    int            capacity;
} FunctionList;

void function_finder_run(const GenesisRom *rom, FunctionList *list,
                         const GameConfig *cfg, const char *diagnostics_dir);
void function_list_free(FunctionList *list);

/* Restrict discovery to [begin, end). The default is the whole cartridge
 * address space ($000000-$7FFFFF), which keeps cartridge output unchanged. */
void function_finder_set_bounds(uint32_t begin, uint32_t end);

/* True if the routine at `start` unconditionally pops its own return address
 * off the stack at entry (Obj_WaitOffscreen idiom). The code generator uses
 * this to emit `jsr`/`bsr` to such a routine as a non-returning tail transfer
 * instead of falling through to the instruction after the call. */
bool function_finder_pops_return_unconditionally(const GenesisRom *rom, uint32_t start);

/* TRAP #trap_num's handler, read from the ROM vector table ($80 + 4*n).
 * True only when the vector points at plausible ROM code (even, past the
 * $200-byte vector table + header, inside the ROM image). Discovery uses it
 * to register the handler as a function; the code generator uses it to call
 * that handler directly. Vectors into RAM or garbage return false. */
bool function_finder_trap_handler(const GenesisRom *rom, unsigned trap_num,
                                  uint32_t *handler_out);

/* Inline argument bytes after the TRAP #vec at `pc` (the TRAP opcode's own
 * address), from game.toml [[trap_inline]]: the TOTAL length after the 2-byte
 * opcode, including any selector word. A vector without an entry has 0. For a
 * selector entry the big-endian word at pc+2 is read from the ROM image
 * (never from a listing) and indexes selector_bytes. Returns false when the
 * selector is out of range or cannot be read; *len_out is then 0 and
 * *selector_out (if non-NULL) holds the word read (0xFFFFFFFF if unreadable).
 * The codegen consumes the same answer, so discovery and emission agree. */
bool function_finder_trap_inline_len(const GenesisRom *rom, const GameConfig *cfg,
                                     uint32_t pc, unsigned vec, uint32_t *len_out,
                                     uint32_t *selector_out);
