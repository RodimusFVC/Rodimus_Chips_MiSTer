// slap_ref.h — C++ reference for the slapstic lockstep bench: MAME src/mame/atari/slapstic.cpp / .h
// (Aaron Giles, BSD-3-Clause), source md5 slapstic.cpp 4e3c743a92e0b78633cc86d78b4101ca, slapstic.h ee523ea1c1676d344a8c5d9e7bc02080.
//
// The chip tables (#define UNKNOWN .. slapstic_table[]) were pasted VERBATIM from slapstic.cpp with sed (command in
// REPORT.md), unedited; they compile against the declaration stub below, which copies slapstic.h's mask_value /
// slapstic_data and the static member list. Everything after the tables is a
// line-for-line transcription of the state classes, checker, device_start / device_reset / change_bank /
// commit_bank. Omitted: logerror, save-state, memory bank / view hookup (change_bank only records m_current_bank),
// the address-space tap (the bench calls test(addr) once per access, with the full CPU address).
#pragma once
#include <cstdint>
#include <memory>
#include <cstdio>
#include <cstdlib>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint32_t offs_t;

struct atari_slapstic_device {
	struct mask_value {
		u16 mask, value;
	};
	struct slapstic_data {
		u8 bankstart;
		u16 bank[4];

		mask_value alt1;
		mask_value alt2;
		mask_value alt3;
		mask_value alt4;
		int altshift;

		mask_value bit1;
		mask_value bit2;
		mask_value bit3c0;
		mask_value bit3s0;
		mask_value bit3c1;
		mask_value bit3s1;
		mask_value bit4;

		mask_value add1;
		mask_value add2;
		mask_value addplus1;
		mask_value addplus2;
		mask_value add3;
	};
	static const slapstic_data slapstic101;
	static const slapstic_data slapstic103;
	static const slapstic_data slapstic104;
	static const slapstic_data slapstic105;
	static const slapstic_data slapstic106;
	static const slapstic_data slapstic107;
	static const slapstic_data slapstic108;
	static const slapstic_data slapstic109;
	static const slapstic_data slapstic110;
	static const slapstic_data slapstic111;
	static const slapstic_data slapstic112;
	static const slapstic_data slapstic113;
	static const slapstic_data slapstic114;
	static const slapstic_data slapstic115;
	static const slapstic_data slapstic116;
	static const slapstic_data slapstic117;
	static const slapstic_data slapstic118;
	static const slapstic_data *const slapstic_table[];
};

// ---------------- VERBATIM from slapstic.cpp ----------------
#define UNKNOWN 0xffff
#define NO_BITWISE          \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN }
#define NO_ADDITIVE         \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN },    \
	{ UNKNOWN,UNKNOWN }


/* slapstic 137412-101: Empire Strikes Back/Tetris */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic101 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0080,0x0090,0x00a0,0x00b0 },/* bank select values */

	/* alternate banking */
	{ 0x1f00,0x1e00 },              /* 1st mask/value in sequence */
	{ 0x1fff,0x1fff },              /* 2nd mask/value in sequence, *outside* of the range */
	{ 0x1ffc,0x1b5c },              /* 3rd mask/value in sequence */
	{ 0x1fcf,0x0080 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x1ff0,0x1540 },              /* 1st mask/value */
	{ 0x1fcf,0x0080 },              /* 2nd mask/value */
	{ 0x1ff3,0x1540 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x1ff3,0x1541 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x1ff3,0x1542 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x1ff3,0x1543 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x1ff8,0x1550 },              /* final mask/value */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-103: Marble Madness */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic103 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0040,0x0050,0x0060,0x0070 },/* bank select values */

	/* alternate banking */
	// Real values, to be worked on later
	{ 0x007f,0x002d },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3d14 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x3d24 },              /* 3rd mask/value in sequence */
	{ 0x3fcf,0x0040 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x34c0 },              /* 1st mask/value in sequence */
	{ 0x3fcf,0x0040 },              /* 2nd mask/value */
	{ 0x3ff3,0x34c0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x34c1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x34c2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x34c3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x34d0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-104: Gauntlet */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic104 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0020,0x0028,0x0030,0x0038 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0069 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3735 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x3764 },              /* 3rd mask/value in sequence */
	{ 0x3fe7,0x0020 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x3d90 },              /* 1st mask/value in sequence */
	{ 0x3fe7,0x0020 },              /* 2nd mask/value */
	{ 0x3ff3,0x3d90 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x3d91 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x3d92 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x3d93 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x3da0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-105: Indiana Jones/Paperboy */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic105 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0010,0x0014,0x0018,0x001c },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x003d },              /* 1st mask/value in sequence */
	{ 0x3fff,0x0092 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x00a4 },              /* 3rd mask/value in sequence */
	{ 0x3ff3,0x0010 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x35b0 },              /* 1st mask/value in sequence */
	{ 0x3ff3,0x0010 },              /* 2nd mask/value */
	{ 0x3ff3,0x35b0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x35b1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x35b2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x35b3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x35c0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-106: Gauntlet II */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic106 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0008,0x000a,0x000c,0x000e },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x002b },              /* 1st mask/value in sequence */
	{ 0x3fff,0x0052 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x0064 },              /* 3rd mask/value in sequence */
	{ 0x3ff9,0x0008 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x3da0 },              /* 1st mask/value in sequence */
	{ 0x3ff9,0x0008 },              /* 2nd mask/value */
	{ 0x3ff3,0x3da0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x3da1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x3da2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x3da3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x3db0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-107: Peter Packrat/Xybots/2p Gauntlet/720 */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic107 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0018,0x001a,0x001c,0x001e },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x006b },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3d52 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x3d64 },              /* 3rd mask/value in sequence */
	{ 0x3ff9,0x0018 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x00a0 },              /* 1st mask/value in sequence */
	{ 0x3ff9,0x0018 },              /* 2nd mask/value */
	{ 0x3ff3,0x00a0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x00a1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x00a2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x00a3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x00b0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-108: Road Runner/Super Sprint */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic108 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0028,0x002a,0x002c,0x002e },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x001f },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3772 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x3764 },              /* 3rd mask/value in sequence */
	{ 0x3ff9,0x0028 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x0060 },              /* 1st mask/value in sequence */
	{ 0x3ff9,0x0028 },              /* 2nd mask/value */
	{ 0x3ff3,0x0060 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x0061 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x0062 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x0063 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x0070 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-109: Championship Sprint/Road Blasters */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic109 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0008,0x000a,0x000c,0x000e },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x002b },              /* 1st mask/value in sequence */
	{ 0x3fff,0x0052 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x0064 },              /* 3rd mask/value in sequence */
	{ 0x3ff9,0x0008 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x3da0 },              /* 1st mask/value in sequence */
	{ 0x3ff9,0x0008 },              /* 2nd mask/value */
	{ 0x3ff3,0x3da0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x3da1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x3da2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x3da3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x3db0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};


/* slapstic 137412-110: Road Blasters/APB */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic110 =
{
	/* basic banking */
	3,                              /* starting bank */
	{ 0x0040,0x0050,0x0060,0x0070 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x002d },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3d14 },              /* 2nd mask/value in sequence */
	{ 0x3ffc,0x3d24 },              /* 3rd mask/value in sequence */
	{ 0x3fcf,0x0040 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	{ 0x3ff0,0x34c0 },              /* 1st mask/value in sequence */
	{ 0x3fcf,0x0040 },              /* 2nd mask/value */
	{ 0x3ff3,0x34c0 },              /* clear bit 0 value on odd /   set bit 1 on even */
	{ 0x3ff3,0x34c1 },              /*   set bit 0 value on odd / clear bit 1 on even */
	{ 0x3ff3,0x34c2 },              /* clear bit 1 value on odd /   set bit 0 on even */
	{ 0x3ff3,0x34c3 },              /*   set bit 1 value on odd / clear bit 0 on even */
	{ 0x3ff8,0x34d0 },              /* final mask/value in sequence */

	/* additive banking */
	NO_ADDITIVE
};



/*************************************
 *
 *  Slapstic-2 definitions
 *
 *************************************/

/* slapstic 137412-111: Pit Fighter (Aug 09, 1990 to Aug 22, 1990) */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic111 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0042,0x0052,0x0062,0x0072 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x000a },              /* 1st mask/value in sequence */
	{ 0x3fff,0x28a4 },              /* 2nd mask/value in sequence */
	{ 0x0784,0x0080 },              /* 3rd mask/value in sequence */
	{ 0x3fcf,0x0042 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x00a1 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x00a2 },              /* 2nd mask/value in sequence */
	{ 0x3c4f,0x284d },              /* +1 mask/value */
	{ 0x3a5f,0x285d },              /* +2 mask/value */
	{ 0x3ff8,0x2800 }               /* final mask/value in sequence */
};


/* slapstic 137412-112: Pit Fighter (Aug 22, 1990 to Oct 01, 1990) */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic112 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x002c,0x003c,0x006c,0x007c },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0014 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x29a0 },              /* 2nd mask/value in sequence */
	{ 0x0073,0x0010 },              /* 3rd mask/value in sequence */
	{ 0x3faf,0x002c },              /* 4th mask/value in sequence */
	2,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x2dce },              /* 1st mask/value in sequence */
	{ 0x3fff,0x2dcf },              /* 2nd mask/value in sequence */
	{ 0x3def,0x15e2 },              /* +1 mask/value */
	{ 0x3fbf,0x15a2 },              /* +2 mask/value */
	{ 0x3ffc,0x1450 }               /* final mask/value in sequence */
};


/* slapstic 137412-113: Pit Fighter (Oct 09, 1990 to Oct 12, 1990) */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic113 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0008,0x0018,0x0028,0x0038 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0059 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x11a5 },              /* 2nd mask/value in sequence */
	{ 0x0860,0x0800 },              /* 3rd mask/value in sequence */
	{ 0x3fcf,0x0008 },              /* 4th mask/value in sequence */
	3,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x049b },              /* 1st mask/value in sequence */
	{ 0x3fff,0x049c },              /* 2nd mask/value in sequence */
	{ 0x3fcf,0x3ec7 },              /* +1 mask/value */
	{ 0x3edf,0x3ed7 },              /* +2 mask/value */
	{ 0x3fff,0x3fb2 }               /* final mask/value in sequence */
};


/* slapstic 137412-114: Pit Fighter (Nov 01, 1990 and later) */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic114 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0040,0x0048,0x0050,0x0058 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0016 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x24de },              /* 2nd mask/value in sequence */
	{ 0x3871,0x0000 },              /* 3rd mask/value in sequence */
	{ 0x3fe7,0x0040 },              /* 4th mask/value in sequence */
	1,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x0ab7 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x0ab8 },              /* 2nd mask/value in sequence */
	{ 0x3f63,0x0d40 },              /* +1 mask/value */
	{ 0x3fd9,0x0dc8 },              /* +2 mask/value */
	{ 0x3fff,0x0ab0 }               /* final mask/value in sequence */
};


/* slapstic 137412-115: Race Drivin' DSK board */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic115 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0020,0x0022,0x0024,0x0026 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0054 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3e01 },              /* 2nd mask/value in sequence */
	{ 0x3879,0x0029 },              /* 3rd mask/value in sequence */
	{ 0x3ff9,0x0020 },              /* 4th mask/value in sequence */
	1,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x2591 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x2592 },              /* 2nd mask/value in sequence */
	{ 0x3fe6,0x3402 },              /* +1 mask/value */
	{ 0x3fb4,0x3410 },              /* +2 mask/value */
	{ 0x3fff,0x34a2 }               /* final mask/value in sequence */
};


/* slapstic 137412-116: Hydra */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic116 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0044,0x004c,0x0054,0x005c },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0069 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x2bab },              /* 2nd mask/value in sequence */
	{ 0x387c,0x0808 },              /* 3rd mask/value in sequence */
	{ 0x3fe7,0x0044 },              /* 4th mask/value in sequence */
	0,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x3f7c },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3f7d },              /* 2nd mask/value in sequence */
	{ 0x3db2,0x3c12 },              /* +1 mask/value */
	{ 0x3fe3,0x3e43 },              /* +2 mask/value */
	{ 0x3fff,0x2ba8 }               /* final mask/value in sequence */
};


/* slapstic 137412-117: Race Drivin' main board */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic117 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0008,0x001a,0x002c,0x003e },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x007d },              /* 1st mask/value in sequence */
	{ 0x3fff,0x3580 },              /* 2nd mask/value in sequence */
	{ 0x0079,0x0020 },              /* 3rd mask/value in sequence */
	{ 0x3fc9,0x0008 },              /* 4th mask/value in sequence */
	1,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x0676 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x0677 },              /* 2nd mask/value in sequence */
	{ 0x3e62,0x1a42 },              /* +1 mask/value */
	{ 0x3e35,0x1a11 },              /* +2 mask/value */
	{ 0x3fff,0x1a42 }               /* final mask/value in sequence */
};


/* slapstic 137412-118: Rampart/Vindicators II */
const atari_slapstic_device::slapstic_data atari_slapstic_device::slapstic118 =
{
	/* basic banking */
	0,                              /* starting bank */
	{ 0x0014,0x0034,0x0054,0x0074 },/* bank select values */

	/* alternate banking */
	{ 0x007f,0x0002 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x1950 },              /* 2nd mask/value in sequence */
	{ 0x0067,0x0020 },              /* 3rd mask/value in sequence */
	{ 0x3f9f,0x0014 },              /* 4th mask/value in sequence */
	3,                              /* shift to get bank from 3rd */

	/* bitwise banking */
	NO_BITWISE,

	/* additive banking */
	{ 0x3fff,0x1958 },              /* 1st mask/value in sequence */
	{ 0x3fff,0x1959 },              /* 2nd mask/value in sequence */
	{ 0x3f73,0x3052 },              /* +1 mask/value */
	{ 0x3f67,0x3042 },              /* +2 mask/value */
	{ 0x3ff8,0x30e0 }               /* final mask/value in sequence */
};



/*************************************
 *
 *  Master slapstic table
 *
 *************************************/

/* master table */
const atari_slapstic_device::slapstic_data *const atari_slapstic_device::slapstic_table[] =
{
	&slapstic101,
	nullptr,      /* never seen */
	&slapstic103,
	&slapstic104,
	&slapstic105,
	&slapstic106,
	&slapstic107,
	&slapstic108,
	&slapstic109,
	&slapstic110,
	&slapstic111,
	&slapstic112,
	&slapstic113,
	&slapstic114,
	&slapstic115,
	&slapstic116,
	&slapstic117,
	&slapstic118
};
// ---------------- end of verbatim block ----------------

// ---------------- transcription of the device ----------------
static inline offs_t make_bitmask(int n) { return n >= 32 ? ~offs_t(0) : ((offs_t(1) << n) - 1); }

struct slap_ref {
	typedef atari_slapstic_device::mask_value mask_value;
	typedef atari_slapstic_device::slapstic_data slapstic_data;
	enum { S_IDLE, S_ACTIVE, S_ALT_VALID, S_ALT_SELECT, S_ALT_COMMIT, S_BIT_LOAD, S_BIT_SET_ODD, S_BIT_SET_EVEN, S_ADD_LOAD, S_ADD_SET };

	struct test {
		offs_t m_m, m_v;
		test() : m_m(0), m_v(0) {}
		test(offs_t m, offs_t v) : m_m(m), m_v(v) {}
		bool operator()(offs_t a) const { return (a & m_m) == m_v; }
	};

	struct checker {
		offs_t m_range_mask, m_range_value, m_shift, m_input_mask;
		checker(offs_t start, offs_t end, offs_t mirror, int data_width, int address_lines) {
			m_range_mask = ~((end - start) | mirror);
			m_range_value = start;
			if(m_range_value & ~m_range_mask) { fprintf(stderr, "The slapstic range %x-%x mirror %x is not masking friendly\n", start, end, mirror); exit(2); }
			m_shift = data_width == 16 ? 1 : 0;
			m_input_mask = make_bitmask(address_lines) << m_shift;
		}
		test test_in(const mask_value &mv) const { return test(m_range_mask | (mv.mask << m_shift), m_range_value | (mv.value << m_shift)); }
		test test_any(const mask_value &mv) const { return test(mv.mask << m_shift, mv.value << m_shift); }
		test test_inside() const { return test(m_range_mask, m_range_value); }
		test test_reset() const { return test(m_range_mask | m_input_mask, m_range_value); }
		test test_bank(u16 b) const { return test(m_range_mask | m_input_mask, m_range_value | (b << m_shift)); }
	};

	struct state {
		slap_ref *m_sl;
		state(slap_ref *sl) : m_sl(sl) {}
		virtual ~state() = default;
		virtual void test(offs_t addr) const = 0;
		virtual u8 state_id() const = 0;
	};

	// Idle state, waits for a reset to go to active
	struct idle : public state {
		struct test m_reset;
		idle(slap_ref *sl, const checker &check, const slapstic_data *) : state(sl) { m_reset = check.test_reset(); }
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_IDLE; }
	};

	// Active state, 101-102, has direct, alt and bitwise, and alt must be done in-range
	struct active_101_102 : public state {
		struct test m_bank[4], m_alt, m_bit;
		active_101_102(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			for(int i=0; i != 4; i++) m_bank[i] = check.test_bank(data->bank[i]);
			m_alt = check.test_in(data->alt1);
			m_bit = check.test_in(data->bit1);
		}
		void test(offs_t addr) const override {
			if(m_bank[0](addr)) { m_sl->change_bank(0); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[1](addr)) { m_sl->change_bank(1); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[2](addr)) { m_sl->change_bank(2); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[3](addr)) { m_sl->change_bank(3); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_alt(addr)) m_sl->m_state = m_sl->m_s_alt_valid.get();
			else if(m_bit(addr)) m_sl->m_state = m_sl->m_s_bit_load.get();
		}
		u8 state_id() const override { return S_ACTIVE; }
	};

	// Active state, 103-110, has direct, alt and bitwise, and alt can be done anywhere
	struct active_103_110 : public state {
		struct test m_bank[4], m_alt, m_bit;
		active_103_110(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			for(int i=0; i != 4; i++) m_bank[i] = check.test_bank(data->bank[i]);
			m_alt = check.test_any(data->alt1);
			m_bit = check.test_in(data->bit1);
		}
		void test(offs_t addr) const override {
			if(m_bank[0](addr)) { m_sl->change_bank(0); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[1](addr)) { m_sl->change_bank(1); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[2](addr)) { m_sl->change_bank(2); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[3](addr)) { m_sl->change_bank(3); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_alt(addr)) m_sl->m_state = m_sl->m_s_alt_valid.get();
			else if(m_bit(addr)) m_sl->m_state = m_sl->m_s_bit_load.get();
		}
		u8 state_id() const override { return S_ACTIVE; }
	};

	// Active state, 111-118, has direct, alt and add, and alt can be done anywhere
	struct active_111_118 : public state {
		struct test m_bank[4], m_alt, m_add;
		active_111_118(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			for(int i=0; i != 4; i++) m_bank[i] = check.test_bank(data->bank[i]);
			m_alt = check.test_any(data->alt1);
			m_add = check.test_in(data->add1);
		}
		void test(offs_t addr) const override {
			if(m_bank[0](addr)) { m_sl->change_bank(0); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[1](addr)) { m_sl->change_bank(1); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[2](addr)) { m_sl->change_bank(2); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_bank[3](addr)) { m_sl->change_bank(3); m_sl->m_state = m_sl->m_s_idle.get(); }
			else if(m_alt(addr)) m_sl->m_state = m_sl->m_s_alt_valid.get();
			else if(m_add(addr)) m_sl->m_state = m_sl->m_s_add_load.get();
		}
		u8 state_id() const override { return S_ACTIVE; }
	};

	// alt validation, 101-102 required to be outside of the range
	struct alt_valid_101_102 : public state {
		struct test m_reset, m_inside, m_valid;
		alt_valid_101_102(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_inside = check.test_inside();
			m_valid = check.test_any(data->alt2);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(!m_inside(addr) && m_valid(addr)) m_sl->m_state = m_sl->m_s_alt_select.get();
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ALT_VALID; }
	};

	// alt validation, 103-110, in-range
	struct alt_valid_103_110 : public state {
		struct test m_reset, m_valid;
		alt_valid_103_110(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_valid = check.test_in(data->alt2);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_valid(addr)) m_sl->m_state = m_sl->m_s_alt_select.get();
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ALT_VALID; }
	};

	// alt validation, 111-118, in-range, can also switch to add
	struct alt_valid_111_118 : public state {
		struct test m_reset, m_valid, m_add;
		alt_valid_111_118(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_valid = check.test_in(data->alt2);
			m_add   = check.test_in(data->add1);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_valid(addr)) m_sl->m_state = m_sl->m_s_alt_select.get();
			else if(m_add(addr)) m_sl->m_state = m_sl->m_s_add_load.get();
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ALT_VALID; }
	};

	// alt selection, 101-110, access must be done in-range
	struct alt_select_101_110 : public state {
		struct test m_reset, m_select;
		int m_shift;
		alt_select_101_110(slap_ref *sl, const checker &check, const slapstic_data *data, int shift) : state(sl) {
			m_reset  = check.test_reset();
			m_select = check.test_in(data->alt3);
			m_shift  = shift + data->altshift;
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_select(addr)) { m_sl->m_loaded_bank = (addr >> m_shift) & 3; m_sl->m_state = m_sl->m_s_alt_commit.get(); }
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ALT_SELECT; }
	};

	// alt selection, 111-118, access can be done anywhere
	struct alt_select_111_118 : public state {
		struct test m_reset, m_select;
		int m_shift;
		alt_select_111_118(slap_ref *sl, const checker &check, const slapstic_data *data, int shift) : state(sl) {
			m_reset  = check.test_reset();
			m_select = check.test_any(data->alt3);
			m_shift  = shift + data->altshift;
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_select(addr)) { m_sl->m_loaded_bank = (addr >> m_shift) & 3; m_sl->m_state = m_sl->m_s_alt_commit.get(); }
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ALT_SELECT; }
	};

	// alt commit
	struct alt_commit : public state {
		struct test m_reset, m_commit;
		alt_commit(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset  = check.test_reset();
			m_commit = check.test_in(data->alt4);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_commit(addr)) { m_sl->commit_bank(); m_sl->m_state = m_sl->m_s_idle.get(); }
		}
		u8 state_id() const override { return S_ALT_COMMIT; }
	};

	// bitwise, load the current bank state
	struct bit_load : public state {
		struct test m_reset, m_load;
		bit_load(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_load  = check.test_in(data->bit2);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_load(addr)) { m_sl->m_loaded_bank = m_sl->m_current_bank; m_sl->m_state = m_sl->m_s_bit_set_odd.get(); }
		}
		u8 state_id() const override { return S_BIT_LOAD; }
	};

	// bitwise, change one bit
	struct bit_set : public state {
		struct test m_reset, m_set0, m_clear0, m_set1, m_clear1, m_commit;
		bool m_is_odd;
		bit_set(slap_ref *sl, const checker &check, const slapstic_data *data, bool is_odd) : state(sl), m_is_odd(is_odd) {
			m_reset  = check.test_reset();
			m_clear0 = check.test_in(is_odd ? data->bit3c0 : data->bit3s1);
			m_set0   = check.test_in(is_odd ? data->bit3s0 : data->bit3c1);
			m_clear1 = check.test_in(is_odd ? data->bit3c1 : data->bit3s0);
			m_set1   = check.test_in(is_odd ? data->bit3s1 : data->bit3c0);
			m_commit = check.test_in(data->bit4);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_clear0(addr)) { m_sl->m_loaded_bank &= ~1; m_sl->m_state = m_is_odd ? m_sl->m_s_bit_set_even.get() : m_sl->m_s_bit_set_odd.get(); }
			else if(m_set0(addr))   { m_sl->m_loaded_bank |= 1;  m_sl->m_state = m_is_odd ? m_sl->m_s_bit_set_even.get() : m_sl->m_s_bit_set_odd.get(); }
			else if(m_clear1(addr)) { m_sl->m_loaded_bank &= ~2; m_sl->m_state = m_is_odd ? m_sl->m_s_bit_set_even.get() : m_sl->m_s_bit_set_odd.get(); }
			else if(m_set1(addr))   { m_sl->m_loaded_bank |= 2;  m_sl->m_state = m_is_odd ? m_sl->m_s_bit_set_even.get() : m_sl->m_s_bit_set_odd.get(); }
			else if(m_commit(addr)) { m_sl->commit_bank(); m_sl->m_state = m_sl->m_s_idle.get(); }
		}
		u8 state_id() const override { return m_is_odd ? S_BIT_SET_ODD : S_BIT_SET_EVEN; }
	};

	// add, load the current bank state
	struct add_load : public state {
		struct test m_reset, m_load;
		add_load(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_load  = check.test_in(data->add2);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_load(addr)) { m_sl->m_loaded_bank = m_sl->m_current_bank; m_sl->m_state = m_sl->m_s_add_set.get(); }
			else m_sl->m_state = m_sl->m_s_active.get();
		}
		u8 state_id() const override { return S_ADD_LOAD; }
	};

	// add, change the bank number
	struct add_set : public state {
		struct test m_reset, m_add1, m_add2, m_end;
		add_set(slap_ref *sl, const checker &check, const slapstic_data *data) : state(sl) {
			m_reset = check.test_reset();
			m_add1  = check.test_in(data->addplus1);
			m_add2  = check.test_in(data->addplus2);
			m_end   = check.test_in(data->add3);
		}
		void test(offs_t addr) const override {
			if(m_reset(addr)) m_sl->m_state = m_sl->m_s_active.get();
			else if(m_add1(addr)) m_sl->m_loaded_bank = (m_sl->m_loaded_bank + 1) & 3;
			else if(m_add2(addr)) m_sl->m_loaded_bank = (m_sl->m_loaded_bank + 2) & 3;
			else if(m_end(addr)) m_sl->m_state = m_sl->m_s_alt_commit.get();
		}
		u8 state_id() const override { return S_ADD_SET; }
	};

	int m_chipnum;
	offs_t m_start, m_end, m_mirror;
	int m_data_width;

	std::unique_ptr<state> m_s_idle, m_s_active, m_s_alt_valid, m_s_alt_select, m_s_alt_commit;
	std::unique_ptr<state> m_s_bit_load, m_s_bit_set_odd, m_s_bit_set_even, m_s_add_load, m_s_add_set;
	const state *m_state;
	u8 m_current_bank = 0;
	u8 m_loaded_bank = 0;

	// constructor + set_range + device_start
	slap_ref(int chipnum, offs_t start, offs_t end, offs_t mirror, int data_width)
		: m_chipnum(chipnum), m_start(start), m_end(end), m_mirror(mirror), m_data_width(data_width)
	{
		checker check(m_start, m_end, m_mirror, m_data_width, m_chipnum == 101 ? 13 : 14);
		const auto *info = atari_slapstic_device::slapstic_table[m_chipnum - 101];

		m_s_idle = std::make_unique<idle>(this, check, info);

		if(m_chipnum <= 102) {
			m_s_active = std::make_unique<active_101_102>(this, check, info);
			m_s_alt_valid = std::make_unique<alt_valid_101_102>(this, check, info);
		} else if(m_chipnum <= 110) {
			m_s_active = std::make_unique<active_103_110>(this, check, info);
			m_s_alt_valid = std::make_unique<alt_valid_103_110>(this, check, info);
		} else {
			m_s_active = std::make_unique<active_111_118>(this, check, info);
			m_s_alt_valid = std::make_unique<alt_valid_111_118>(this, check, info);
		}

		if(m_chipnum <= 110)
			m_s_alt_select = std::make_unique<alt_select_101_110>(this, check, info, m_data_width == 16 ? 1 : 0);
		else
			m_s_alt_select = std::make_unique<alt_select_111_118>(this, check, info, m_data_width == 16 ? 1 : 0);

		m_s_alt_commit = std::make_unique<alt_commit>(this, check, info);

		if(m_chipnum <= 110) {
			m_s_bit_load = std::make_unique<bit_load>(this, check, info);
			m_s_bit_set_odd  = std::make_unique<bit_set>(this, check, info, true);
			m_s_bit_set_even = std::make_unique<bit_set>(this, check, info, false);
		}

		if(m_chipnum >= 111) {
			m_s_add_load = std::make_unique<add_load>(this, check, info);
			m_s_add_set  = std::make_unique<add_set> (this, check, info);
		}

		m_state = m_s_idle.get();
	}

	void device_reset() {
		m_state = m_s_idle.get();
		change_bank(atari_slapstic_device::slapstic_table[m_chipnum - 101]->bankstart);
	}
	void change_bank(int bank) { m_current_bank = bank; }
	void commit_bank() { change_bank(m_loaded_bank); }

	// the address-space tap: one call per bus access (read or write), full CPU address
	void tap(offs_t addr) { m_state->test(addr); }
	u8 state_id() const { return m_state->state_id(); }
};
