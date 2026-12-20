// SPDX-License-Identifier: MIT
#include <asm/kwprof.h>
#include <linux/compiler.h>
#include <linux/string.h>
#include <linux/threads.h>

struct kw_prof_layout {
	struct kw_prof_header hdr;
	struct kw_prof_ring rings[NR_CPUS];
	char files[KW_PROF_MAX_FILES][KW_PROF_PATH_SIZE];
};

/*
 * Single contiguous v2 layout so `exports.kw_prof` (address of &kw_prof.hdr)
 * matches `rings_off` and `files_off` directly in linear memory.
 */
struct kw_prof_layout kw_prof_data __visible = {
	.hdr = {
		.version   = KW_PROF_VERSION,
		.flags     = 0,
		.period    = 0,
		.nr_cpus   = NR_CPUS,
		.ring      = KW_PROF_RING_ENTRIES,
		.rec       = KW_PROF_REC_SIZE,
		.stride    = sizeof(struct kw_prof_ring),
		.rings_off = offsetof(struct kw_prof_layout, rings),
		.bit       = 0,
		.files_off = offsetof(struct kw_prof_layout, files),
		.max_files = KW_PROF_MAX_FILES,
		.path_size = KW_PROF_PATH_SIZE,
		.nr_files  = 0,
		.words_off = 0,
	},
};

void kw_prof_record(u32 cpu, u8 kind, u64 pc, u64 block,
		    u32 pid, u32 tgid, u32 file, u64 off, const char *comm)
{
	struct kw_prof_ring *r;
	struct kw_prof_sample *s;
	u32 head, tail;

	if (likely(READ_ONCE(kw_prof_data.hdr.flags) == 0))
		return;
	if (cpu >= NR_CPUS)
		return;

	r = &kw_prof_data.rings[cpu];
	head = READ_ONCE(r->head);
	tail = READ_ONCE(r->tail);
	if ((u32)(head - tail) >= KW_PROF_RING_ENTRIES) {
		WRITE_ONCE(r->dropped, READ_ONCE(r->dropped) + 1U);
		return;
	}

	s = &r->samples[head & (KW_PROF_RING_ENTRIES - 1U)];
	s->pc = pc;
	s->block = block;
	s->reserved = 0;
	s->pid = pid;
	s->tgid = tgid;
	s->cpu = (u16)cpu;
	s->kind = kind;
	s->tier = 0;
	s->file = file;
	s->off = off;
	if (comm) {
		size_t n = strnlen(comm, sizeof(s->comm) - 1);
		memcpy(s->comm, comm, n);
		s->comm[n] = '\0';
	} else {
		s->comm[0] = '\0';
	}

	smp_wmb();
	WRITE_ONCE(r->head, head + 1U);
}
