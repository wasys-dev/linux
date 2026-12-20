/* SPDX-License-Identifier: MIT */
#ifndef _ASM_WASM_KWPROF_H
#define _ASM_WASM_KWPROF_H

#include <linux/threads.h>
#include <linux/types.h>

/*
 * Wire-compatible v2 profiler ring header matching unkernel's Profiler
 * (struct kw_prof). Off by default (flags == 0): callers check
 * kw_prof_enabled() before recording a sample.
 */
#define KW_PROF_VERSION      2U
#define KW_PROF_FLAG_TIME    1U
#define KW_PROF_FLAG_INSNS   2U

#define KW_PROF_KIND_USER    1U
#define KW_PROF_KIND_KERNEL  2U
#define KW_PROF_KIND_IDLE    3U
#define KW_PROF_KIND_INSN    4U

#define KW_PROF_FILE_ANON    0U
#define KW_PROF_FILE_FULL    0xfffffffeU
#define KW_PROF_FILE_UNKNOWN 0xffffffffU

#define KW_PROF_RING_ENTRIES 256U
#define KW_PROF_REC_SIZE     64U
#define KW_PROF_MAX_FILES    64U
#define KW_PROF_PATH_SIZE    128U

struct kw_prof_sample {
	u64 pc;          /* +0  */
	u64 block;       /* +8  */
	u64 reserved;    /* +16 */
	u32 pid;         /* +24 */
	u32 tgid;        /* +28 */
	u16 cpu;         /* +32 */
	u8  kind;        /* +34 */
	u8  tier;        /* +35 */
	u32 file;        /* +36 */
	char comm[16];   /* +40 */
	u64 off;         /* +56 */
};

struct kw_prof_ring {
	u32 head;                              /* +0  */
	u32 dropped;                           /* +4  */
	u8  pad0[24];                          /* +8  */
	u32 tail;                              /* +32 */
	u8  pad1[28];                          /* +36 */
	struct kw_prof_sample samples[KW_PROF_RING_ENTRIES]; /* +64 */
};

struct kw_prof_header {
	u32 version;     /* +0  */
	u32 flags;       /* +4  */
	u64 period;      /* +8  */
	u32 nr_cpus;     /* +16 */
	u32 ring;        /* +20 */
	u32 rec;         /* +24 */
	u32 stride;      /* +28 */
	u32 rings_off;   /* +32 */
	u32 bit;         /* +36 */
	u32 files_off;   /* +40 */
	u32 max_files;   /* +44 */
	u32 path_size;   /* +48 */
	u32 nr_files;    /* +52 */
	u32 words_off;   /* +56 */
	u32 pad;         /* +60 */
};

_Static_assert(sizeof(struct kw_prof_sample) == KW_PROF_REC_SIZE,
	       "kw_prof_sample must be 64 bytes");
_Static_assert(sizeof(struct kw_prof_header) == 64U,
	       "kw_prof_header must be 64 bytes");

struct kw_prof_layout {
	struct kw_prof_header hdr;
	struct kw_prof_ring rings[NR_CPUS];
	char files[KW_PROF_MAX_FILES][KW_PROF_PATH_SIZE];
};

extern struct kw_prof_layout kw_prof_data;

static inline bool kw_prof_enabled(void)
{
	return unlikely(READ_ONCE(kw_prof_data.hdr.flags) != 0);
}

void kw_prof_record(u32 cpu, u8 kind, u64 pc, u64 block,
		    u32 pid, u32 tgid, u32 file, u64 off, const char *comm);

#endif /* _ASM_WASM_KWPROF_H */
