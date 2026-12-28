/*	SCCS Id: @(#)testing.c 3.4	2003/08/11	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "artifact.h"

STATIC_DCL void NDECL(test_readobjnam);
STATIC_DCL void NDECL(test_levelgen);
STATIC_DCL struct trap *FDECL(place_test_wall_trap, (int, int, int));
STATIC_DCL int FDECL(pick_test_option, (const char *, const char *const *, int));
STATIC_DCL void NDECL(linked_trap_testmenu);
STATIC_DCL void NDECL(test_linked_volleys);
STATIC_DCL void NDECL(test_explosive_cloud);
STATIC_DCL void NDECL(test_linked_gas);
STATIC_DCL boolean FDECL(free_test_square, (int, int));
STATIC_DCL int FDECL(pick_test_weapon, (const char *));
STATIC_DCL const struct trap_timing *FDECL(pick_test_timing, (const char *));
STATIC_DCL void FDECL(arm_test_weapon_trap, (struct trap *, int));
STATIC_DCL void NDECL(test_linked_weapons);
STATIC_DCL void NDECL(test_swinging_blades);
STATIC_DCL void NDECL(test_rolling_boulders);
STATIC_DCL void FDECL(place_trigger_columns, (int));
STATIC_DCL void NDECL(test_light_beams);
STATIC_DCL void NDECL(test_tripwire_webs);
STATIC_DCL void NDECL(test_detection_fields);
STATIC_DCL void NDECL(test_mummy_ambush);

#define TEST_READOBJNAM 1
#define TEST_LEVELGEN 2
#define TEST_LINKED_TRAPS 3
#define TEST_EXPLOSIVE_CLOUD 4

int
wiz_testmenu()
{
	winid tmpwin;
	int n, how;
	char buf[BUFSZ];
	char incntlet = 'a';
	menu_item *selected;
	anything any;

	tmpwin = create_nhwindow(NHW_MENU);
	start_menu(tmpwin);
	any.a_void = 0;		/* zero out all bits */

	Sprintf(buf, "Select test to run:");
	add_menu(tmpwin, NO_GLYPH, &any, 0, 0, ATR_BOLD, buf, MENU_UNSELECTED);
	
	Sprintf(buf, "Test readobjnam()");
	any.a_int = TEST_READOBJNAM;	/* must be non-zero */
	add_menu(tmpwin, NO_GLYPH, &any,
		incntlet, 0, ATR_NONE, buf,
		MENU_UNSELECTED);
	incntlet++;

	Sprintf(buf, "Test level generation");
	any.a_int = TEST_LEVELGEN;	/* must be non-zero */
	add_menu(tmpwin, NO_GLYPH, &any,
		incntlet, 0, ATR_NONE, buf,
		MENU_UNSELECTED);
	incntlet++;

	Sprintf(buf, "Place linked traps...");
	any.a_int = TEST_LINKED_TRAPS;	/* must be non-zero */
	add_menu(tmpwin, NO_GLYPH, &any,
		incntlet, 0, ATR_NONE, buf,
		MENU_UNSELECTED);
	incntlet++;

	Sprintf(buf, "Release explosive gas");
	any.a_int = TEST_EXPLOSIVE_CLOUD;	/* must be non-zero */
	add_menu(tmpwin, NO_GLYPH, &any,
		incntlet, 0, ATR_NONE, buf,
		MENU_UNSELECTED);
	incntlet++;
	
	end_menu(tmpwin, "Select test to run:");

	how = PICK_ONE;
	n = select_menu(tmpwin, how, &selected);
	destroy_nhwindow(tmpwin);
	
	if (n > 0) {
		switch(selected[0].item.a_int) {
			case TEST_READOBJNAM:
				test_readobjnam();
				break;
			case TEST_LEVELGEN:
				test_levelgen();
				break;
			case TEST_LINKED_TRAPS:
				linked_trap_testmenu();
				break;
			case TEST_EXPLOSIVE_CLOUD:
				test_explosive_cloud();
				break;
		}
		free(selected);
	}

	return 0;
}

/* Returns the index of the option that the player picks, or -1 if they cancel. */
STATIC_OVL int
pick_test_option(const char *prompt, const char *const *names, int nnames)
{
	winid tmpwin;
	menu_item *selected;
	anything any;
	int i, n;

	tmpwin = create_nhwindow(NHW_MENU);
	start_menu(tmpwin);
	for (i = 0; i < nnames; i++) {
		any.a_void = 0;		/* zero out all bits */
		any.a_int = i + 1;	/* must be non-zero */
		add_menu(tmpwin, NO_GLYPH, &any,
			'a' + i, 0, ATR_NONE, names[i],
			MENU_UNSELECTED);
	}
	end_menu(tmpwin, prompt);

	n = select_menu(tmpwin, PICK_ONE, &selected);
	destroy_nhwindow(tmpwin);
	if (n <= 0)
		return -1;
	i = selected[0].item.a_int - 1;
	free(selected);
	return i;
}

/* Puts a pressure plate two squares to your west, a mummy trap three squares to your east, and an occupied sarcophagus two
 * squares to your north. */
STATIC_OVL void
test_mummy_ambush(void)
{
	static const struct trap_timing timing = { 2, 0, 0, DELAY_SOUND_GROANING, FALSE };
	struct linked_trap *set;
	struct trap *trap;
	struct obj *box;

	if (!free_test_square(u.ux - 2, u.uy) || !free_test_square(u.ux + 3, u.uy) || !free_test_square(u.ux, u.uy - 2)) {
		pline("There isn't enough room here.");
		return;
	}
	set = make_linked_trap(LINK_AMBUSH, &timing);
	add_trigger(set, maketrap(u.ux - 2, u.uy, PRESSURE_PLATE));
	trap = maketrap(u.ux + 3, u.uy, MUMMY_TRAP);
	add_trigger(set, trap);
	add_effector(set, trap);
	box = mksobj_at(SARCOPHAGUS, u.ux, u.uy - 2, NO_MKOBJ_FLAGS);
	box->spe = BURIAL_RANDOM;
	add_sarcophagus_trap(set, box);
	newsym(u.ux, u.uy - 2);
	pline("Placed a mummy ambush.");
}

STATIC_OVL void
linked_trap_testmenu(void)
{
	static const char *const names[] = { "Arrow and dart traps", "Gas traps", "Weapon traps", "Swinging blades", "Rolling boulders", "Light beams", "Tripwire webs",
		"Magical detection fields", "Mummy ambush" };
	static void (*const place[])(void) = { test_linked_volleys, test_linked_gas, test_linked_weapons, test_swinging_blades, test_rolling_boulders, test_light_beams, test_tripwire_webs,
		test_detection_fields, test_mummy_ambush };
	int i = pick_test_option("Place which linked traps around you?", names, SIZE(names));

	if (i >= 0)
		place[i]();
}

void
test_readobjnam()
{
	int i;
	int wishreturn;
	struct obj * otmp;
	char buf[BUFSZ];
	char buf2[BUFSZ];
	boolean savestate;

#define TEST(str, correct_condition) do{										\
	Strcpy(buf, (str));															\
	Strcpy(buf2, buf);															\
	otmp = readobjnam(buf, &wishreturn, WISH_WIZARD|WISH_ARTALLOW);				\
	if (otmp == &zeroobj) {														\
		pline("wish failed: \"%s\"", buf2);										\
	}																			\
	else if (!(correct_condition)) {											\
		fully_identify_obj(otmp);												\
		pline("wrong item: \"%s\" (got %s)", buf2, xname(otmp));				\
	}																			\
	if (otmp != &zeroobj)														\
		delobj(otmp);}while(0)


	/* blanket test to try to wish for all objects */
	for (i=1; i < NUM_OBJECTS; i++) {
		/* skip non-objects that exist just for additional descriptions */
		if (!obj_descr[(objects[i].oc_name_idx)].oc_name) continue;
		/* known and acceptable failures */
		if (i == CLOAK || i == SHOES || i == GAUNTLETS ||	// both a common item and a class; common item wishable with material
			i == HANDGUN ||	// unused item and synonym for pistol
			i == GUN ||		// unused item and a class
			i == GOLD_PIECE)// correctly gives a gold piece, which is not an object
			continue;
		/* save old name_known state; set to TRUE so simple_typename() gives real name */
		savestate = objects[i].oc_name_known;
		objects[i].oc_name_known = 1;
		/* test */
		TEST(simple_typename(i), otmp->otyp == i);
		/* restore old name_known state */
		objects[i].oc_name_known = savestate;
	}

	/* blanket test to try to wish for 2 of all mergable objects */
	for (i=1; i < NUM_OBJECTS; i++) {
		/* skip non-objects that exist just for additional descriptions */
		if (!obj_descr[(objects[i].oc_name_idx)].oc_name) continue;
		/* skip non-mergable objects */
		if (!objects[i].oc_merge) continue;
		/* known and acceptable failures */
		if (i == GOLD_PIECE)// correctly gives 2 gold pieces, which are not an object
		/* save old name_known state; set to TRUE so simple_typename() gives real name */
		savestate = objects[i].oc_name_known;
		objects[i].oc_name_known = 1;
		/* test */
		Sprintf(buf2, "2 %s", makeplural(simple_typename(i)));
		TEST(buf2, otmp->otyp == i && otmp->quan == 2);
		/* restore old name_known state */
		objects[i].oc_name_known = savestate;
	}

	/* blanket test to try to wish for all artifacts */
	for (i=1; i < NROFARTIFACTS; i++) {
		/* known and acceptable failures */
		if (i == ART_GENOCIDE ||	// gives scroll, which is acceptable since it's literally the same name
			i == ART_NECRONOMICON || i == ART_BOOK_OF_LOST_NAMES || i == ART_BOOK_OF_INFINITE_SPELLS)//gives randomly of the three
			continue;
		/* save old artifact-existance state */
		savestate = artinstance[i].exists;
		artinstance[i].exists = 0;
		/* test */
		TEST(artiname(i), otmp->oartifact == i);
		/* restore old artifact-existance state */
		artinstance[i].exists = savestate;
	}

	/* blanket test to try to wish for a statue of every monster */
	for (i=LOW_PM; i < NUMMONS; i++) {
		/* known and acceptable failures */
		if (i == PM_HUMAN_WEREWOLF || i == PM_HUMAN_WERERAT || i == PM_HUMAN_WEREJACKAL ||	//gives animal form (of same name)
			i == PM_LONG_WORM_TAIL || i == PM_HUNTING_HORROR_TAIL || i == PM_CHORISTER_TRAIN)// gives main creature
			continue;
		Sprintf(buf2, "statue of %s",
			type_is_pname(&mons[i]) ? mons[i].mname : an(mons[i].mname));
		TEST(buf2, otmp->otyp == STATUE && otmp->corpsenm == i);
	}

	/* tests for specific items */
	TEST("potion of green dragon blood", otmp->otyp == POT_BLOOD && otmp->corpsenm == PM_GREEN_DRAGON);
	TEST("2 potions of tengu blood", otmp->otyp == POT_BLOOD && otmp->corpsenm == PM_TENGU && otmp->quan == 2);
	TEST("tin of spinach", otmp->otyp == TIN && otmp->spe == 1);
	TEST("healing potion", otmp->otyp == POT_HEALING);

#undef TEST
}

/* 
 * attempts to generate every level many times,
 * to catch segfaults, impossible()s, and panic()s.
 *   excludes the Endgame
 *   excludes Ludios if the portal didn't generate
 */
void
test_levelgen(void)
{
	int i, j;
	struct d_level newlevel;
	struct d_level curlevel = u.uz;
	int newlev;
	boolean inverted;
	boolean savestate = quest_status.got_quest;
	quest_status.got_quest = TRUE;
	boolean breakout = FALSE;

	extern int n_dgns;	// from dungeon.c
    for (i = 0; i < n_dgns; i++)
	{
		newlevel.dnum = i;
		newlevel.dlevel = 1;
		goto_level(&newlevel, FALSE, FALSE, FALSE);
		inverted = (dungeons[u.uz.dnum].entry_lev == dungeons[u.uz.dnum].num_dunlevs);
		do {
			for (j=0; j<40; j++){
				(void)wiz_makemap();
				if(iflags.cut_level_gen_test) {
					iflags.cut_level_gen_test = FALSE;
					breakout = TRUE;
					goto breakout;
				}
			}
			if ((!inverted) ? !Is_botlevel(&u.uz) : u.uz.dlevel != 1) {
				newlev = depth(&u.uz) + ((!inverted) ? 1 : -1);
				get_level(&newlevel, newlev);
				goto_level(&newlevel, FALSE, FALSE, FALSE);
			}
			else
				break;
		}while(TRUE);
	}
breakout:
	quest_status.got_quest = savestate;

	if(!breakout)
		goto_level(&curlevel, FALSE, FALSE, FALSE);
}

/* Puts a trap that fires or releases gas in the first wall in direction dx along row y, facing back towards you. */
STATIC_OVL struct trap *
place_test_wall_trap(int y, int dx, int ttyp)
{
	struct trap *trap;
	int x = u.ux;

	while (isok(x, y) && ZAP_POS(levl[x][y].typ) && !closed_door(x, y))
		x += dx;
	if (x == u.ux || !isok(x, y) || !IS_ROCK(levl[x][y].typ) || t_at(x, y))
		return (struct trap *)0;

	trap = maketrap(x, y, ttyp);
	trap->pure_effector = 1;
	trap->shotdx = -dx;
	return trap;
}

/* Releases explosive gas on a square that you pick, with a fuse that you pick. */
STATIC_OVL void
test_explosive_cloud(void)
{
	coord cc;
	char buf[BUFSZ];
	int fuse;

	cc.x = u.ux;
	cc.y = u.uy;
	pline("Where do you want to release the gas?");
	if (getpos(&cc, TRUE, "the desired position") < 0)
		return;
	if (!gas_can_enter(cc.x, cc.y)) {
		pline("There's no room for gas there.");
		return;
	}
	getlin("How many turns should the fuse be? [1-100, default random 4-6]", buf);
	if (*buf == '\033')
		return;
	(void) mungspaces(buf);
	fuse = *buf ? atoi(buf) : rn1(3, 4);
	if (fuse < 1 || fuse > 100) {
		pline("The fuse must be from 1 to 100 turns.");
		return;
	}
	(void) create_explosive_cloud(cc.x, cc.y, 4, fuse, FALSE);
	pline("Gas hisses out, with a fuse of %d.", fuse);
}

/* Surrounds you with pressure plates linked to gas traps in the walls to either side, with a gas that you pick. */
STATIC_OVL void
test_linked_gas(void)
{
	static const char *const gases[] = { "Volatile gas", "Stinking cloud", "Acid gas", "Drying gas" };	/* in order of GAS_ constants */
	struct linked_trap *set;
	struct trap *trap;
	int dx, dy, x, y, nplates = 0, nvents = 0;
	int gas_type = pick_test_option("Which gas?", gases, SIZE(gases));

	if (gas_type < 0)
		return;
	set = make_linked_trap(LINK_GAS, (struct trap_timing *)0);
	for (dx = -1; dx <= 1; dx += 2) {
		if ((trap = place_test_wall_trap(u.uy, dx, GAS_TRAP)) != 0) {
			trap->gas_type = gas_type;
			add_effector(set, trap);
			pline("%s vent: fuse of %d.", dx < 0 ? "West" : "East", trap->fuse);
			nvents++;
		}
	}
	for (dx = -1; dx <= 1; dx++) {
		for (dy = -1; dy <= 1; dy++) {
			x = u.ux + dx;
			y = u.uy + dy;
			if ((!dx && !dy) || !isok(x, y) || !SPACE_POS(levl[x][y].typ) || IS_FURNITURE(levl[x][y].typ) || t_at(x, y))
				continue;
			trap = maketrap(x, y, PRESSURE_PLATE);
			seetrap(trap);
			add_trigger(set, trap);
			nplates++;
		}
	}
	pline("Placed %d pressure plates and %d gas traps.", nplates, nvents);
}

/* together, these have every expert trait that traps can use */
static const struct {
	int otyp;	/* 0 keeps the trap's random weapon and form */
	unsigned long form;
} test_weapons[] = {
	{ 0, 0L },
	{ MACE, ETRAIT_HEW },
	{ MORNING_STAR, ETRAIT_STUNNING_STRIKE },
	{ GREAT_MACE, ETRAIT_KNOCK_BACK },
	{ BATTLE_AXE, ETRAIT_FELL },
	{ MOON_AXE, ETRAIT_HEW },
	{ SCYTHE, ETRAIT_FELL },
	{ SPEAR, ETRAIT_FOCUS_FIRE },
	{ LONG_SWORD, ETRAIT_FOCUS_FIRE },
	{ SCIMITAR, 0L },
	{ BARDICHE, ETRAIT_HEW },
	{ BULLWHIP, 0L },
};
static const char *const test_weapon_names[SIZE(test_weapons)] = {
	"random weapon and form",
	"mace: hew, penetrate armor, anti-undead",
	"morning star: stunning strike, bleed, penetrate armor, anti-undead",
	"great mace: knock back, penetrate armor, anti-undead",
	"battle-axe: fell, cleave",
	"moon axe: hew (which prevents its cleave)",
	"scythe: fell, bleed, cleave",
	"spear: focus fire, puncture, stop thrust",
	"long sword: focus fire, graze, stop thrust",
	"scimitar: striking, long slash",
	"bardiche: hew, long slash",
	"bullwhip: whip tricks",
};

/* Returns an index into test_weapons[], or -1 for no trap. */
STATIC_OVL int
pick_test_weapon(const char *where)
{
	char prompt[BUFSZ];

	Sprintf(prompt, "%s trap: which weapon? (Escape for no trap)", where);
	return pick_test_option(prompt, test_weapon_names, SIZE(test_weapon_names));
}

/* Returns null for no trap. */
STATIC_OVL const struct trap_timing *
pick_test_timing(const char *where)
{
	static const struct trap_timing timings[] = {
		{ 0, 0, 0 },
		{ 0, 2, 0 },
		{ 0, 2, 1 },
		{ 1, 0, 0 },
		{ 2, 2, 1 },
	};
	static const char *const names[SIZE(timings)] = {
		"at once",
		"three times at once",
		"at once, then on each of the next two turns",
		"after 1 turn",
		"after 2 turns, then on each of the next two turns",
	};
	char prompt[BUFSZ];
	int i;

	Sprintf(prompt, "%s trap: when does it strike? (Escape for no trap)", where);
	i = pick_test_option(prompt, names, SIZE(names));
	return i < 0 ? (const struct trap_timing *)0 : &timings[i];
}

/* choice is an index into test_weapons[] */
STATIC_OVL void
arm_test_weapon_trap(struct trap *trap, int choice)
{
	struct obj *weapon;

	if (!test_weapons[choice].otyp)
		return;
	weapon = mksobj(test_weapons[choice].otyp, NO_MKOBJ_FLAGS);
	weapon->quan = 1L;
	weapon->owt = weight(weapon);
	set_trap_ammo(trap, weapon);
	weapon->o_e_trait = test_weapons[choice].form;
}

STATIC_OVL boolean
free_test_square(int x, int y)
{
	return isok(x, y) && SPACE_POS(levl[x][y].typ) && !IS_FURNITURE(levl[x][y].typ) && !t_at(x, y);
}

/* Puts a pressure plate on either side of you, each linked to a weapon trap just beyond it that strikes the plate's square,
 * and an unlinked weapon trap to the north. */
STATIC_OVL void
test_linked_weapons(void)
{
	const struct trap_timing *timing;
	struct linked_trap *set;
	struct trap *trap;
	const char *where;
	int dx, x, choice, nplaced = 0;

	for (dx = -1; dx <= 1; dx += 2) {
		x = u.ux + dx;
		where = dx < 0 ? "West" : "East";
		if (!free_test_square(x, u.uy) || !isok(x + dx, u.uy) || t_at(x + dx, u.uy)) {
			pline("There's no room for the %s trap.", dx < 0 ? "west" : "east");
			continue;
		}
		if ((choice = pick_test_weapon(where)) < 0 || !(timing = pick_test_timing(where)))
			continue;
		set = make_linked_trap(LINK_WEAPON, timing);
		trap = maketrap(x + dx, u.uy, WEAPON_TRAP);
		trap->pure_effector = 1;
		trap->shotdx = -dx;
		add_effector(set, trap);
		arm_test_weapon_trap(trap, choice);

		trap = maketrap(x, u.uy, PRESSURE_PLATE);
		seetrap(trap);
		add_trigger(set, trap);
		nplaced++;
	}
	if (!free_test_square(u.ux, u.uy - 1))
		pline("There's no room for the north trap.");
	else if ((choice = pick_test_weapon("North (attacks its own square)")) >= 0) {
		trap = maketrap(u.ux, u.uy - 1, WEAPON_TRAP);
		seetrap(trap);
		arm_test_weapon_trap(trap, choice);
		nplaced++;
	}
	pline("Placed %d weapon traps.", nplaced);
}

/* Puts three weapon traps to your northeast that never stop swinging at every other square to your east. */
STATIC_OVL void
test_swinging_blades(void)
{
	static const struct trap_timing patterns[] = {
		{ 3, 0, 0, DELAY_SOUND_GRINDING, TRUE },
		{ 2, 1, 1, DELAY_SOUND_GRINDING, TRUE },
		{ 2, 0, 0, DELAY_SOUND_GRINDING, TRUE },
		{ 3, 2, 1, DELAY_SOUND_GRINDING, TRUE },
	};
	static const char *const names[SIZE(patterns)] = { "pause, pause, hit", "pause, hit, hit", "pause, hit", "pause, pause, hit, hit, hit" };
	struct linked_trap *set;
	struct trap *trap;
	struct obj *weapon;
	int x, nplaced = 0;
	int pattern = pick_test_option("Which pattern?", names, SIZE(names));

	if (pattern < 0)
		return;
	set = make_linked_trap(LINK_WEAPON, &patterns[pattern]);
	for (x = u.ux + 1; x <= u.ux + 5; x += 2) {
		if (!free_test_square(x, u.uy) || !free_test_square(x, u.uy - 1))
			continue;
		trap = maketrap(x, u.uy - 1, WEAPON_TRAP);
		trap->pure_effector = 1;
		trap->shotdy = 1;
		weapon = mksobj(MACUAHUITL, NO_MKOBJ_FLAGS);
		weapon->quan = 1L;
		weapon->owt = weight(weapon);
		set_trap_ammo(trap, weapon);
		add_effector(set, trap);
		nplaced++;
	}
	if (nplaced)
		start_continuous_trap(set);
	else
		delete_linked_trap(set);
	pline("Placed %d swinging blades.", nplaced);
}

/* Puts up to three boulders to your east that never stop rolling north and south across every other column. */
STATIC_OVL void
test_rolling_boulders(void)
{
	static const struct trap_timing timing = { 2, 0, 0, DELAY_SOUND_GRINDING, TRUE };
	struct linked_trap *set = make_linked_trap(LINK_BOULDER, &timing);
	struct trap *trap;
	int x, dy, nplaced = 0;

	for (x = u.ux + 2; x <= u.ux + 6; x += 2) {
		for (dy = -2; dy <= 2; dy++)
			if (!free_test_square(x, u.uy + dy))
				break;
		if (dy <= 2 || !(trap = maketrap(x, u.uy - 2, ROLLING_BOULDER_TRAP)))
			continue;
		trap->pure_effector = 1;
		set_boulder_launch(trap, x, u.uy - 2, x, u.uy + 2);
		add_effector(set, trap);
		nplaced++;
	}
	if (nplaced)
		start_continuous_trap(set);
	else
		delete_linked_trap(set);
	pline("Placed %d rolling boulders. They need columns five squares high.", nplaced);
}

/* Puts a column of hidden triggers of the given type two squares to either side of you, linked to arrow traps in that
 * side's wall. */
STATIC_OVL void
place_trigger_columns(int ttyp)
{
	static const struct trap_timing slow = { 2, 0, 0 };
	struct linked_trap *set;
	struct trap *trap;
	int dx, dy, x, y, ntriggers = 0, nshooters = 0;

	for (dx = -1; dx <= 1; dx += 2) {
		set = make_linked_trap(LINK_VOLLEY, dx < 0 ? (struct trap_timing *)0 : &slow);
		x = u.ux + 2 * dx;
		for (dy = -1; dy <= 1; dy++) {
			y = u.uy + dy;
			if ((trap = place_test_wall_trap(y, dx, ARROW_TRAP)) != 0) {
				add_effector(set, trap);
				nshooters++;
			}
			if (!free_test_square(x, y))
				continue;
			add_trigger(set, maketrap(x, y, ttyp));
			ntriggers++;
		}
	}
	pline("Placed %d %ss and %d arrow traps, in %s.", ntriggers, defsyms[trap_to_defsym(ttyp)].explanation, nshooters,
		levl[u.ux][u.uy].lit ? "a lit area" : "an unlit area");
	pline("West: fires at once. East: fires after %d turns.", slow.initial_delay);
}

STATIC_OVL void
test_light_beams(void)
{
	place_trigger_columns(LIGHT_BEAM);
}

STATIC_OVL void
test_tripwire_webs(void)
{
	place_trigger_columns(TRIPWIRE_WEB);
}

STATIC_OVL void
test_detection_fields(void)
{
	place_trigger_columns(DETECTION_FIELD);
}

/* Surrounds you with pressure plates linked to shooting traps in the walls to either side. Plates on each
 * side set off that side's traps, and the middle east trap is shared by both. */
STATIC_OVL void
test_linked_volleys(void)
{
	static const struct trap_timing slow = { 4, 2, 2 };
	static const struct trap_timing burst = { 0, 1, 0 };
	struct linked_trap *west = make_linked_trap(LINK_VOLLEY, &slow);
	struct linked_trap *east = make_linked_trap(LINK_VOLLEY, &burst);
	struct trap *trap;
	int dx, dy, x, y, nplates = 0, nshooters = 0;

	for (dy = -1; dy <= 1; dy++) {
		if ((trap = place_test_wall_trap(u.uy + dy, -1, ARROW_TRAP)) != 0) {
			add_effector(west, trap);
			nshooters++;
		}
		if ((trap = place_test_wall_trap(u.uy + dy, 1, DART_TRAP)) != 0) {
			add_effector(east, trap);
			if (!dy)
				add_effector(west, trap);
			nshooters++;
		}
	}

	for (dx = -6; dx <= 6; dx++) {
		for (dy = -1; dy <= 1; dy++) {
			x = u.ux + dx;
			y = u.uy + dy;
			if (!dx || !((dx + dy) & 1) || !isok(x, y) || !couldsee(x, y))
				continue;
			if (!SPACE_POS(levl[x][y].typ) || IS_FURNITURE(levl[x][y].typ) || t_at(x, y))
				continue;
			trap = maketrap(x, y, PRESSURE_PLATE);
			seetrap(trap);
			add_trigger(dx < 0 ? west : east, trap);
			nplates++;
		}
	}
	pline("Placed %d pressure plates and %d shooting traps.", nplates, nshooters);
	pline("West: fires after %d turns, then %d more times, %d turns apart. East: fires twice at once.",
		slow.initial_delay, slow.repeats, slow.repeat_delay);
}
