/*	SCCS Id: @(#)traptype.h	3.4	2026/12/25	*/
/* NetHack may be freely redistributed.  See license for details. */

#ifndef TRAPTYPE_H
#define TRAPTYPE_H

/* Note: if adding/removing a trap, adjust trap_engravings[] in mklev.c */
enum {
	NO_TRAP = 0,
	ARROW_TRAP,
	DART_TRAP,
	ROCKTRAP,
	SQKY_BOARD,
	BEAR_TRAP,
	LANDMINE,
	ROLLING_BOULDER_TRAP,
	SLP_GAS_TRAP,
	RUST_TRAP,
	FIRE_TRAP,
	PIT,
	SPIKED_PIT,
	HOLE,
	TRAPDOOR,
	TELEP_TRAP,
	LEVEL_TELEP,
	MAGIC_PORTAL,
	WEB,
	STATUE_TRAP,
	MAGIC_TRAP,
	ANTI_MAGIC,
	POLY_TRAP,
	VIVI_TRAP,
	MUMMY_TRAP,
	SWITCH_TRAP,
	FLESH_HOOK,
	PRESSURE_PLATE,
	GAS_TRAP,
	WEAPON_TRAP,
	LIGHT_BEAM,
	TRIPWIRE_WEB,
	TRAPNUM
};

#define MTRAPSEEN_LISTSIZE	((TRAPNUM-1)/32 + 1)

#endif /* TRAPTYPE_H */
