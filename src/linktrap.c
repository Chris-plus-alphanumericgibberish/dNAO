/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "lev.h"
#include "mattkbp.h"
#include "xhity.h"

#define SHOOTING_TRAP_RANGE	(2*BOLT_LIM)

STATIC_DCL void FDECL(add_link, (struct linked_trap *, struct trap *, boolean));
STATIC_DCL void FDECL(free_link, (struct trap_link *));
STATIC_DCL void FDECL(free_linked_trap, (struct linked_trap *));
STATIC_DCL void FDECL(free_if_spent, (struct linked_trap *));
STATIC_DCL void FDECL(prime_triggered_by, (struct primed_links *, struct trap *, int));
STATIC_DCL boolean FDECL(linked_trap_busy, (struct linked_trap *));
STATIC_DCL void FDECL(activate_linked_trap, (struct linked_trap *));
STATIC_DCL void FDECL(set_off_linked_trap, (struct linked_trap *, long));
STATIC_DCL boolean FDECL(can_shoot, (struct trap *));
STATIC_DCL boolean FDECL(load_shot, (struct trap *, struct volley_shot *, struct trap *));
STATIC_DCL void FDECL(fire_shooting_traps, (struct linked_trap *));
STATIC_DCL void FDECL(release_linked_gas, (struct linked_trap *));
STATIC_DCL void FDECL(save_links, (int, struct trap_link *));
STATIC_DCL void FDECL(rest_links, (int, struct linked_trap *, boolean));
STATIC_DCL void FDECL(relink_traps, (struct trap_link *, int));

/* a weapon that is out of its trap, making an attack */
struct trap_swing {
	struct trap *trap;	/* may be destroyed by the attack */
	struct trap swinger;	/* a copy, to attack with */
	struct obj *weapon;
	int cleave_turn;	/* which side of its target to cleave first, 1 or -1 */
	boolean announce;	/* say that it swings out, if the hero can see it */
};

STATIC_DCL boolean FDECL(attack_can_enter, (int, int));
STATIC_DCL boolean FDECL(faces_open_square, (struct trap *));
STATIC_DCL struct obj *FDECL(unload_trap, (struct trap *, struct trap *));
STATIC_DCL int FDECL(trap_weapon_attack, (struct trap *, struct obj **, int, int));
STATIC_DCL void FDECL(trap_weapon_cleave, (struct trap_swing *, int, int));
STATIC_DCL void FDECL(return_trap_weapon, (struct trap_swing *, int, int));
STATIC_DCL int FDECL(swing_trap_weapon, (struct trap_swing *, int, int, boolean));
STATIC_DCL boolean FDECL(can_strike, (struct trap *));
STATIC_DCL void FDECL(swing_linked_weapons, (struct linked_trap *));
STATIC_DCL void FDECL(roll_linked_boulders, (struct linked_trap *));
STATIC_DCL struct obj *FDECL(trapped_sarcophagus, (struct trap *));
STATIC_DCL int FDECL(burst_doors_around, (int, int));
STATIC_DCL void FDECL(use_up_sarcophagus_trap, (struct trap *));
STATIC_DCL void FDECL(spring_ambush, (struct linked_trap *));

/* the current level's linked traps */
static struct linked_trap *linked_traps = (struct linked_trap *)0;

/* Creates a linked trap with no members on the current level. If timing is null, it goes off once, without delay. */
struct linked_trap *
make_linked_trap(int type, const struct trap_timing *timing)
{
	struct linked_trap *set = (struct linked_trap *) alloc(sizeof(struct linked_trap));

	(void) memset((genericptr_t)set, 0, sizeof(struct linked_trap));
	set->type = type;
	if (timing)
		set->timing = *timing;
	set->nlink = linked_traps;
	linked_traps = set;
	return set;
}

/* Adds a link to the end of the set's triggers or effectors. The trap may be null, to be filled in later. */
STATIC_OVL void
add_link(struct linked_trap *set, struct trap *trap, boolean is_trigger)
{
	struct trap_link *link = (struct trap_link *) alloc(sizeof(struct trap_link));
	struct trap_link **tail = is_trigger ? &set->triggers : &set->effectors;

	(void) memset((genericptr_t)link, 0, sizeof(struct trap_link));
	link->set = set;
	link->is_trigger = is_trigger;
	while (*tail)
		tail = &(*tail)->next_in_set;
	*tail = link;

	if (trap) {
		link->trap = trap;
		link->next_for_trap = trap->links;
		trap->links = link;
	}
}

void
add_trigger(struct linked_trap *set, struct trap *trap)
{
	add_link(set, trap, TRUE);
}

/* Makes the trap go off with the linked trap. Doesn't make it a pure effector. */
void
add_effector(struct linked_trap *set, struct trap *trap)
{
	add_link(set, trap, FALSE);
}

/* Removes a link from both its trap and its set, and frees it. */
STATIC_OVL void
free_link(struct trap_link *link)
{
	struct trap_link **prev;

	for (prev = link->is_trigger ? &link->set->triggers : &link->set->effectors; *prev != link; prev = &(*prev)->next_in_set)
		;
	*prev = link->next_in_set;

	if (link->trap) {
		for (prev = &link->trap->links; *prev != link; prev = &(*prev)->next_for_trap)
			;
		*prev = link->next_for_trap;
	}
	free((genericptr_t)link);
}

STATIC_OVL void
free_linked_trap(struct linked_trap *set)
{
	struct linked_trap **prev;

	stop_all_timers(set->timed);
	while (set->triggers)
		free_link(set->triggers);
	while (set->effectors)
		free_link(set->effectors);

	for (prev = &linked_traps; *prev != set; prev = &(*prev)->nlink)
		;
	*prev = set->nlink;
	free((genericptr_t)set);
}

/* Deletes a linked trap along with all of the traps in it, even those that are also in other sets. */
void
delete_linked_trap(struct linked_trap *set)
{
	/* keeps the set from being freed along with its last trigger */
	set->primed++;
	while (set->triggers)
		deltrap(set->triggers->trap);
	while (set->effectors)
		deltrap(set->effectors->trap);
	free_linked_trap(set);
}

/* Frees the linked trap if it can't go off any more. */
STATIC_OVL void
free_if_spent(struct linked_trap *set)
{
	if (!set->triggers && !set->primed && !set->timed)
		free_linked_trap(set);
}

void
unlink_trap(struct trap *trap)
{
	while (trap->links) {
		struct linked_trap *set = trap->links->set;

		free_link(trap->links);
		free_if_spent(set);
	}
}

/* Is the linked trap waiting to go off, going off, done going off this turn, or still affecting the level? */
STATIC_OVL boolean
linked_trap_busy(struct linked_trap *set)
{
	struct trap_link *link;

	if (set->timed || set->firing || set->last_fired == monstermoves)
		return TRUE;
	if (set->type == LINK_GAS) {
		for (link = set->effectors; link; link = link->next_in_set)
			if (spreading_cloud_from(link->trap->tx + link->trap->shotdx, link->trap->ty + link->trap->shotdy))
				return TRUE;
	}
	return FALSE;
}

/* Returns the DELAY_SOUND_* that setting off a trigger at x,y would start, or -1 for none. Fills in whether the trigger
 * is linked to anything, and whether it would set something off immediately. */
STATIC_OVL int
trigger_delay_sound(int x, int y, boolean *linked, boolean *immediate)
{
	struct trap *trap;
	struct trap_link *link;
	int sound = -1;

	*linked = *immediate = FALSE;
	for (trap = ftrap; trap; trap = trap->ntrap) {
		if (trap->tx != x || trap->ty != y || trap->pure_effector)
			continue;
		for (link = trap->links; link; link = link->next_for_trap) {
			if (!link->is_trigger)
				continue;
			*linked = TRUE;
			if (linked_trap_busy(link->set))
				continue;
			if (!link->set->timing.initial_delay) {
				*immediate = TRUE;
				return -1;
			}
			sound = link->set->timing.delay_sound;
		}
	}
	return sound;
}

/* Returns the end of a message about a trigger at x,y being set off, which hints at what it does. */
const char *
trigger_message_suffix(int x, int y)
{
	boolean linked, immediate;
	int sound = trigger_delay_sound(x, y, &linked, &immediate);

	if (immediate)
		return "!";
	if (sound < 0)
		return linked ? "." : ", but nothing happens.";
	switch (sound) {
	case DELAY_SOUND_HISSING:
		return ", and a faint hissing starts!";
	case DELAY_SOUND_GROANING:
		return ", and angry groaning starts all around!";
	default:
		return ", and something starts grinding in the walls!";
	}
}

/* Lets the hero hear any delayed trap that setting off a trigger at x,y would start, without revealing the trigger. */
void
hear_trigger_delay(int x, int y)
{
	boolean linked, immediate;
	int sound = trigger_delay_sound(x, y, &linked, &immediate);

	switch (sound) {
	case -1:
		break;
	case DELAY_SOUND_HISSING:
		You_hear("a faint hissing start!");
		break;
	case DELAY_SOUND_GROANING:
		You_hear("angry groaning all around!");
		break;
	default:
		You_hear("something start grinding in the walls!");
		break;
	}
}

/* Adds the linked traps triggered by trap to primed, for the given PRIMED_BY_* reason. */
STATIC_OVL void
prime_triggered_by(struct primed_links *primed, struct trap *trap, int reason)
{
	struct trap_link *link;
	int i;

	for (link = trap->links; link; link = link->next_for_trap) {
		if (!link->is_trigger)
			continue;
		for (i = 0; i < primed->nsets && primed->sets[i].set != link->set; i++)
			;
		if (i == primed->nsets) {
			struct primed_set *sets = (struct primed_set *) alloc((i + 1) * sizeof(struct primed_set));

			if (primed->sets) {
				(void) memcpy((genericptr_t)sets, (genericptr_t)primed->sets, i * sizeof(struct primed_set));
				free((genericptr_t)primed->sets);
			}
			sets[i].set = link->set;
			sets[i].reasons = 0;
			link->set->primed++;
			primed->sets = sets;
			primed->nsets++;
		}
		primed->sets[i].reasons |= reason;
	}
}

/* Notes which linked traps would be set off by trap, and with whole_square, by other traps on its square.
 * They stay valid until passed to resolve_linked_traps(), which must always follow. */
void
prime_linked_traps(struct primed_links *primed, struct trap *trap, boolean whole_square)
{
	struct trap *other;

	primed->uz = u.uz;
	primed->nsets = 0;
	primed->sets = (struct primed_set *)0;

	prime_triggered_by(primed, trap, PRIMED_BY_TRAP);
	if (!whole_square)
		return;

	/* temporary traps that aren't really on the level don't share their square */
	for (other = ftrap; other && other != trap; other = other->ntrap)
		;
	if (!other)
		return;
	for (other = ftrap; other; other = other->ntrap)
		if (other != trap && other->tx == trap->tx && other->ty == trap->ty && !other->pure_effector)
			prime_triggered_by(primed, other, PRIMED_BY_SQUARE);
}

/* Sets off the linked traps that were primed for any of the given PRIMED_BY_* reasons, and forgets the rest. */
void
resolve_linked_traps(struct primed_links *primed, int reasons)
{
	int i;

	/* leaving the level has already freed its linked traps */
	if (on_level(&primed->uz, &u.uz)) {
		for (i = 0; i < primed->nsets; i++) {
			struct linked_trap *set = primed->sets[i].set;

			if (primed->sets[i].reasons & reasons)
				activate_linked_trap(set);
			set->primed--;
			free_if_spent(set);
		}
	}
	if (primed->sets)
		free((genericptr_t)primed->sets);
	primed->sets = (struct primed_set *)0;
	primed->nsets = 0;
}

/* Sets off a linked trap, after its initial delay if it has one. Does nothing if it is busy. */
STATIC_OVL void
activate_linked_trap(struct linked_trap *set)
{
	/* its own effects can set off its triggers */
	if (linked_trap_busy(set))
		return;

	set->repeat = 0;
	if (set->timing.initial_delay)
		(void) start_timer((long)set->timing.initial_delay, TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)set);
	else
		set_off_linked_trap(set, monstermoves);
}

/* Starts a new cycle of a linked trap with continuous timing. Must be called once it has been set up. */
void
start_continuous_trap(struct linked_trap *set)
{
	set->repeat = 0;
	(void) start_timer((long)max(set->timing.initial_delay, 1), TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)set);
}

/* Reschedules a continuous linked trap that was due by the given turn to when a later cycle would first go off, without
 * setting it off. */
STATIC_OVL void
skip_missed_cycles(struct linked_trap *set, long until)
{
	int repeat_time = set->timing.repeats * set->timing.repeat_delay;
	int cycle = max(set->timing.initial_delay, 1) + repeat_time;
	long due;

	due = stop_timer(LINKED_TRAP_FIRE, set->timed) - (long)set->repeat * set->timing.repeat_delay;
	due += ((until - due) / cycle + 1) * cycle;
	set->repeat = 0;
	(void) start_timer(due - monstermoves, TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)set);
}

/* Timer callback: sets off a linked trap that was due at the given time. May free it. */
void
linked_trap_timeout(genericptr_t arg, long timeout)
{
	struct linked_trap *set = (struct linked_trap *) arg;

	/* keeps it from being freed if its effects destroy its last trigger */
	set->primed++;
	set_off_linked_trap(set, timeout);
	set->primed--;
	free_if_spent(set);
}

/* Sets off the current level's linked traps that were due by the given turn, in the order that they were due. Continuous
 * ones aren't set off, only rescheduled in step. */
void
run_elapsed_linked_traps(long until)
{
	struct linked_trap *set, *next;
	long timeout;

	for (set = linked_traps; set; set = set->nlink)
		if (set->timing.continuous && set->timed && set->timed->timeout <= until)
			skip_missed_cycles(set, until);

	/* start over each time, since going off can free linked traps or restart their timers */
	do {
		next = (struct linked_trap *)0;
		for (set = linked_traps; set; set = set->nlink)
			if (set->timed && set->timed->timeout <= until
				&& (!next || set->timed->timeout < next->timed->timeout))
				next = set;
		if (next) {
			timeout = stop_timer(LINKED_TRAP_FIRE, next->timed);
			linked_trap_timeout((genericptr_t)next, timeout);
		}
	} while (next);
}

/* Makes the effectors go off, and arranges any repeats. When is the time that this was due, which may be in the past. */
STATIC_OVL void
set_off_linked_trap(struct linked_trap *set, long when)
{
	coord save_bhitpos;

	save_bhitpos = bhitpos;
	set->firing = 1;
	set->last_fired = when;
	for (;;) {
		switch (set->type) {
		case LINK_VOLLEY:
			fire_shooting_traps(set);
			break;
		case LINK_GAS:
			release_linked_gas(set);
			break;
		case LINK_WEAPON:
			swing_linked_weapons(set);
			break;
		case LINK_BOULDER:
			roll_linked_boulders(set);
			break;
		case LINK_AMBUSH:
			spring_ambush(set);
			break;
		default:
			impossible("linked trap of unknown type %d", set->type);
			break;
		}
		if (set->timing.repeat_delay || set->repeat >= set->timing.repeats)
			break;
		set->repeat++;
	}
	set->firing = 0;
	bhitpos = save_bhitpos;

	if (set->repeat < set->timing.repeats) {
		set->repeat++;
		(void) start_timer(when + set->timing.repeat_delay - monstermoves, TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)set);
	}
	else if (set->timing.continuous && set->effectors)
		start_continuous_trap(set);
}

STATIC_OVL boolean
attack_can_enter(int x, int y)
{
	return isok(x, y) && ZAP_POS(levl[x][y].typ) && (!closed_door(x, y) || IS_BARS(x, y));
}

STATIC_OVL boolean
faces_open_square(struct trap *trap)
{
	if (!trap->shotdx && !trap->shotdy)
		return TRUE;
	return attack_can_enter(trap->tx + trap->shotdx, trap->ty + trap->shotdy);
}

STATIC_OVL boolean
can_shoot(struct trap *trap)
{
	return (trap->ttyp == ARROW_TRAP || trap->ttyp == DART_TRAP) && trap->ammo && faces_open_square(trap);
}

/* Takes one object out of the trap's ammo, which must not be empty, and returns it.
 * Fills in copy with a copy of the trap that stays valid if the trap is destroyed. */
STATIC_OVL struct obj *
unload_trap(struct trap *trap, struct trap *copy)
{
	struct obj *ammo = trap->ammo;

	if (ammo->quan > 1L)
		ammo = splitobj(ammo, 1L);
	extract_nobj(ammo, &trap->ammo);
	ammo->otrap = (struct trap *)0;

	*copy = *trap;
	copy->ntrap = (struct trap *)0;
	copy->ammo = (struct obj *)0;
	copy->links = (struct trap_link *)0;
	return ammo;
}

/* Takes a projectile out of the trap and fills in shot and shooter to shoot it. Returns FALSE if the trap can't shoot. */
STATIC_OVL boolean
load_shot(struct trap *trap, struct volley_shot *shot, struct trap *shooter)
{
	if (!can_shoot(trap))
		return FALSE;

	(void) memset((genericptr_t)shot, 0, sizeof(struct volley_shot));
	shot->ammo = unload_trap(trap, shooter);
	shot->vpointer = (genericptr_t)shooter;
	shot->x = trap->tx;
	shot->y = trap->ty;
	shot->dx = trap->shotdx;
	shot->dy = trap->shotdy;
	shot->range = (shot->dx || shot->dy) ? SHOOTING_TRAP_RANGE : 0;
	return TRUE;
}

/* Shoots one projectile from each of the set's arrow and dart traps, all at once. */
STATIC_OVL void
fire_shooting_traps(struct linked_trap *set)
{
	struct trap_link *link;
	struct volley_shot *shots;
	struct trap *shooters;
	int nshooters = 0, nshots = 0;
	boolean visible = FALSE, nearby = FALSE;

	for (link = set->effectors; link; link = link->next_in_set) {
		nshooters++;
		if (couldsee(link->trap->tx, link->trap->ty))
			nearby = TRUE;
	}
	if (!nshooters)
		return;

	shots = (struct volley_shot *) alloc(nshooters * sizeof(struct volley_shot));
	shooters = (struct trap *) alloc(nshooters * sizeof(struct trap));

	for (link = set->effectors; link; link = link->next_in_set) {
		struct trap *trap = link->trap;

		if (!load_shot(trap, &shots[nshots], &shooters[nshots]))
			continue;
		nshots++;

		if (cansee(trap->tx, trap->ty)) {
			seetrap(trap);
			visible = TRUE;
		}
	}

	if (nshots) {
		if (visible) {
			stop_occupation();
			if (nshots == 1)
				pline("%s shoots out!", An(xname(shots[0].ammo)));
			else
				pline("A volley of projectiles shoots out!");
		}
		(void) projectile_volley((struct monst *)0, shots, nshots, HMON_PROJECTILE|HMON_FIRED|HMON_TRAP, FALSE);
	}
	else if (nearby)
		You_hear("a loud click!");

	free((genericptr_t)shots);
	free((genericptr_t)shooters);
}

/* Makes a weapon attack from a trap against whoever is at x,y. The weapon must be free, and is set to null
 * if it is destroyed. Returns MM_* flags. */
STATIC_OVL int
trap_weapon_attack(struct trap *swinger, struct obj **weapon, int x, int y)
{
	struct monst *mdef = creature_at(x, y);
	struct attack swing = { AT_WEAP, AD_PHYS, 0, 0, .bodypart = ATKBP(NONE) };
	boolean youdef, hit, graze;
	int vis, accuracy, dieroll, longdie, result;
	unsigned long longslash = 0L;

	if (!mdef)
		return MM_MISS;
	if (mdef == &youmonst && (u.usteed || u.urider) && !rn2(2))
		mdef = u.usteed ? u.usteed : u.urider;
	youdef = (mdef == &youmonst);
	if (youdef && Invulnerable) {
		You("are unharmed!");
		return MM_MISS;
	}

	bhitpos.x = x;
	bhitpos.y = y;
	vis = getvis((struct monst *)0, mdef, 0, 0);
	if (vis && cansee(swinger->tx, swinger->ty))
		vis |= VIS_MAGR;

	if (miss_via_insubstantial((struct monst *)0, mdef, &swing, *weapon, vis))
		return MM_MISS;

	dieroll = rnd(20);
	accuracy = tohitval((struct monst *)0, mdef, &swing, *weapon, (genericptr_t)swinger, HMON_WHACK|HMON_TRAP, 0, (int *)0);
	hit = !shield_aura_deflects(mdef) && !grace_dodges(mdef) && (accuracy > dieroll || (dieroll == 1 && accuracy > -10));
	graze = !hit && (trap_etraits(*weapon) & ETRAIT_GRAZE)
		&& accuracy > (traps_are_expert() ? dieroll - 20 : dieroll + 10 - rnd(20));
	if (hit && (trap_etraits(*weapon) & ETRAIT_LONG_SLASH)) {
		longdie = dieroll;
		while (longslash < 4 && accuracy > (traps_are_expert() ? longdie + 20 : longdie + 40 - rnd(20))) {
			longdie += 20;
			longslash++;
		}
	}
	if (!hit && !graze) {
		if (vis & VIS_MDEF)
			miss(xname(*weapon), mdef);
		if (youdef || (!mdef->msleeping && mdef->mcanmove))
			wakeup2(mdef, FALSE);
		return MM_MISS;
	}
	if (mantle_stops_blow((struct monst *)0, mdef, weapon, vis, (boolean *)0))
		return MM_MISS;

	if (vis & VIS_MDEF)
		pline("%s %s %s!", The(xname(*weapon)), vtense(xname(*weapon), hit ? "hit" : "graze"), youdef ? "you" : mon_nam(mdef));
	result = hmon_general_modifiers((struct monst *)0, mdef, &swing, &swing, weapon, (genericptr_t)swinger, HMON_TRAP|HMON_WHACK,
		graze ? graze_damage(*weapon, mdef, (struct monst *)0) : 0, 0, FALSE, dieroll, FALSE, -1, longslash);
	if (!(result & MM_DEF_DIED))
		wakeup2(mdef, FALSE);
	if (*weapon)
		passive_obj2((struct monst *)0, mdef, *weapon, (struct attack *)0, (struct attack *)0);
	return result;
}

/* A weapon trap's whip tries to trip or disarm mdef. defwep is a weapon that mdef is wielding, or null. */
void
trap_whip_tricks(struct trap *trap, struct obj *whip, struct monst *mdef, struct obj *defwep)
{
	boolean youdef = (mdef == &youmonst);
	boolean vis = youdef || canseemon(mdef);
	boolean own_square = (trap->tx == x(mdef) && trap->ty == y(mdef));
	int size = whip->objsize + (traps_are_expert() ? 2 : 0);
	boolean trip = could_trip_at_size(size, mdef);
	boolean disarm = defwep && !rn2(5);
	const char *whose = youdef ? "your" : s_suffix(mon_nam(mdef));
	const char *hand;
	char the_weapon[BUFSZ], target[BUFSZ];
	int where_to;

	if (trip && disarm)
		trip = rn2(2);

	if (trip) {
		if (vis)
			pline("%s wraps around %s %s!", The(xname(whip)), whose, mbodypart(mdef, LEG));
		if (trip_attempt_at_size(size, mdef, (traps_are_expert() ? P_EXPERT : P_SKILLED) - P_UNSKILLED, !own_square) == TRIP_FAIL
			&& vis)
			pline("But %s slips free!", the(xname(whip)));
		return;
	}
	if (!disarm)
		return;

	Strcpy(the_weapon, the(xname(defwep)));
	hand = mbodypart(mdef, HAND);
	if (bimanual_mon(defwep, mdef))
		hand = makeplural(hand);
	Sprintf(target, "%s %s", whose, hand);
	if (defwep->otyp == BALL) {
		if (vis)
			pline("%s fails to wrap around %s.", The(xname(whip)), the_weapon);
		return;
	}
	if (vis)
		pline("%s wraps around %s in %s!", The(xname(whip)), the_weapon, target);
	if (!rn2(4)) {
		if (vis)
			pline("But %s slips free!", the(xname(whip)));
		return;
	}

	where_to = (!own_square && attack_can_enter(trap->tx, trap->ty) && rn2(2)) ? WHIPDISARM_ATTACKERFEET : WHIPDISARM_DEFENDERFEET;
	where_to = whip_disarm_to((struct monst *)0, mdef, defwep, where_to, trap->tx, trap->ty);
	if (!vis)
		return;
	switch (where_to) {
	case WHIPDISARM_WELD:
		pline("But %s is welded to %s!", the_weapon, target);
		break;
	case WHIPDISARM_GLAMDRING:
		pline("But Glamdring resists being ripped out of %s!", target);
		break;
	case WHIPDISARM_DIRGE:
		pline("But Dirge holds onto your hands!");
		break;
	case WHIPDISARM_ATTACKERFEET:
		pline("%s is yanked out of %s!", upstart(the_weapon), target);
		break;
	case WHIPDISARM_DEFENDERFEET:
		pline("%s is yanked to the %s!", upstart(the_weapon), surface(x(mdef), y(mdef)));
		break;
	}
}

/* May attack a creature on one of the two squares beside x,y that are also next to the trap. */
STATIC_OVL void
trap_weapon_cleave(struct trap_swing *swing, int x, int y)
{
	struct trap *swinger = &swing->swinger;
	int dx = sgn(x - swinger->tx), dy = sgn(y - swinger->ty);
	int turn = swing->cleave_turn;
	int i, nx, ny;
	struct monst *mdef;

	if (!swing->weapon || (!dx && !dy))
		return;
	if (!(trap_etraits(swing->weapon) & ETRAIT_CLEAVE) || swing->weapon->o_e_trait == ETRAIT_HEW)
		return;
	if (!traps_are_expert() && !rn2(4))
		return;

	for (i = 0; i < 2; i++, turn = -turn) {
		/* 45 degrees around the trap */
		nx = swinger->tx + sgn(dx - turn * dy);
		ny = swinger->ty + sgn(dy + turn * dx);
		if (!attack_can_enter(nx, ny))
			continue;
		mdef = creature_at(nx, ny);
		if (mdef) {
			(void) trap_weapon_attack(swinger, &swing->weapon, nx, ny);
			return;
		}
	}
}

/* Puts a weapon back into its trap, or drops it at x,y if the trap was destroyed. */
STATIC_OVL void
return_trap_weapon(struct trap_swing *swing, int x, int y)
{
	struct obj *weapon = swing->weapon;
	struct trap *trap;

	if (!weapon)
		return;
	swing->weapon = (struct obj *)0;

	for (trap = ftrap; trap && trap != swing->trap; trap = trap->ntrap)
		;
	if (trap && trap->ttyp == WEAPON_TRAP && trap->tx == swing->swinger.tx && trap->ty == swing->swinger.ty) {
		weapon->where = OBJ_INTRAP;
		weapon->otrap = trap;
		weapon->nobj = trap->ammo;
		trap->ammo = weapon;
	}
	else if (!flooreffects(weapon, x, y, "fall")) {
		place_object(weapon, x, y);
		stackobj(weapon);
		newsym(x, y);
	}
}

/* Attacks x,y with a weapon that is out of its trap, which may also cleave, then puts it back. announce controls only
 * the message that it swings out, not whether it hits. Returns MM_* flags for the attack on x,y. */
STATIC_OVL int
swing_trap_weapon(struct trap_swing *swing, int x, int y, boolean announce)
{
	boolean at_you = (x == u.ux && y == u.uy);
	struct monst *mdef = creature_at(x, y);
	boolean empty = !mdef;
	int result;

	if (announce && (cansee(swing->swinger.tx, swing->swinger.ty) || cansee(x, y) || at_you)) {
		stop_occupation();
		pline("%s %s out%s!", An(xname(swing->weapon)),
			vtense(xname(swing->weapon), attack_mask(swing->weapon, 0, 0, (struct monst *)0) == PIERCE ? "thrust" : "swing"),
			at_you ? " at you" : "");
	}
	result = trap_weapon_attack(&swing->swinger, &swing->weapon, x, y);
	if (empty || (result & MM_DEF_DIED))
		trap_weapon_cleave(swing, x, y);
	return_trap_weapon(swing, x, y);
	return result;
}

/* Makes a weapon trap, which must have a weapon, attack whoever is at x,y. May destroy the trap. Returns MM_* flags. */
int
spring_weapon_trap(struct trap *trap, int x, int y)
{
	struct trap_swing swing;

	if (cansee(trap->tx, trap->ty))
		seetrap(trap);
	swing.trap = trap;
	swing.weapon = unload_trap(trap, &swing.swinger);
	swing.cleave_turn = (monstermoves & 1) ? 1 : -1;
	return swing_trap_weapon(&swing, x, y, TRUE);
}

STATIC_OVL boolean
can_strike(struct trap *trap)
{
	return trap->ttyp == WEAPON_TRAP && trap->ammo && faces_open_square(trap);
}

/* Makes one attack with each of the set's weapon traps. */
STATIC_OVL void
swing_linked_weapons(struct linked_trap *set)
{
	struct trap_link *link;
	struct trap_swing *swings;
	int neffectors = 0, nswings = 0, i;
	boolean noticed = FALSE, nearby = FALSE;
	/* repeats on the same turn aren't announced */
	boolean announce = !set->repeat || set->timing.repeat_delay;
	/* the turn of the first swing, plus the number of repeats, so that each repeat switches sides */
	long cleave_order = monstermoves - (long)set->repeat * set->timing.repeat_delay + set->repeat;

	for (link = set->effectors; link; link = link->next_in_set)
		neffectors++;
	if (!neffectors)
		return;

	/* take out all of the weapons first, since the attacks can destroy traps */
	swings = (struct trap_swing *) alloc(neffectors * sizeof(struct trap_swing));
	for (link = set->effectors; link; link = link->next_in_set) {
		struct trap *trap = link->trap;
		int x = trap->tx + trap->shotdx, y = trap->ty + trap->shotdy;
		boolean in_view = cansee(trap->tx, trap->ty) || cansee(x, y) || (x == u.ux && y == u.uy);
		boolean beside_you = distmin(x, y, u.ux, u.uy) <= 1;

		/* continuous ones would be too noisy from any further away */
		if (set->timing.continuous ? beside_you : couldsee(trap->tx, trap->ty))
			nearby = TRUE;
		if (!can_strike(trap))
			continue;
		swings[nswings].announce = announce && (!set->timing.continuous || beside_you || !trap->tseen);
		if (cansee(trap->tx, trap->ty) || (set->timing.continuous && in_view && !Blind))
			seetrap(trap);
		if (in_view)
			noticed = TRUE;
		swings[nswings].trap = trap;
		swings[nswings].weapon = unload_trap(trap, &swings[nswings].swinger);
		swings[nswings].cleave_turn = (cleave_order & 1) ? 1 : -1;
		nswings++;
	}

	if (announce && nearby && !noticed && (nswings || !set->timing.continuous))
		You_hear(nswings ? "a loud whoosh!" : "a loud click!");

	for (i = 0; i < nswings; i++) {
		struct trap *swinger = &swings[i].swinger;

		(void) swing_trap_weapon(&swings[i], swinger->tx + swinger->shotdx, swinger->ty + swinger->shotdy, swings[i].announce);
	}
	free((genericptr_t)swings);
}

/* Rolls the boulders of all of the set's rolling boulder traps. */
STATIC_OVL void
roll_linked_boulders(struct linked_trap *set)
{
	struct trap_link *link;
	struct trap *rollers;
	int neffectors = 0, nrollers = 0, nnew = 0;
	boolean beside_you = FALSE;

	for (link = set->effectors; link; link = link->next_in_set)
		neffectors++;
	if (!neffectors)
		return;

	/* copy them all first, since the boulders can destroy traps */
	rollers = (struct trap *) alloc(neffectors * sizeof(struct trap));
	for (link = set->effectors; link; link = link->next_in_set) {
		struct trap *trap = link->trap;
		int x = trap->launch.x, y = trap->launch.y;
		int dx = sgn(trap->launch2.x - x), dy = sgn(trap->launch2.y - y);
		boolean in_view = FALSE;

		if (trap->ttyp != ROLLING_BOULDER_TRAP
			|| (!sobj_at(BOULDER, x, y) && !sobj_at(BOULDER, trap->launch2.x, trap->launch2.y))
		)
			continue;
		for (;; x += dx, y += dy) {
			if (cansee(x, y))
				in_view = TRUE;
			if (distmin(x, y, u.ux, u.uy) <= 1)
				beside_you = TRUE;
			if ((x == trap->launch2.x && y == trap->launch2.y) || (!dx && !dy))
				break;
		}
		/* these traps are never seen, so use once to remember that the boulder has been */
		if (in_view && !trap->once) {
			trap->once = 1;
			nnew++;
		}
		rollers[nrollers++] = *trap;
	}

	if (nnew || beside_you)
		stop_occupation();
	if (nnew)
		pline("%s across the passage!", nnew == 1 ? "A boulder rolls" : "Boulders roll");
	else if (beside_you) {
		if (Blind)
			You_hear("a boulder rolling past.");
		else
			pline("A boulder rolls past.");
	}

	roll_trap_boulders(rollers, nrollers);
	free((genericptr_t)rollers);
}

/* Does the trap set off any linked traps that have a delay? */
boolean
triggers_delayed_trap(struct trap *trap)
{
	struct trap_link *link;

	for (link = trap->links; link; link = link->next_for_trap)
		if (link->is_trigger && link->set->timing.initial_delay)
			return TRUE;
	return FALSE;
}

/* Puts a sarcophagus trap under a sarcophagus that someone is buried in, and makes it both a trigger and an effector of set. */
void
add_sarcophagus_trap(struct linked_trap *set, struct obj *box)
{
	struct trap *trap = maketrap(box->ox, box->oy, SARCOPHAGUS_TRAP);

	if (!trap)
		return;
	trap->statueid = box->o_id;
	add_trigger(set, trap);
	add_effector(set, trap);
}

/* Returns the sarcophagus trap's sarcophagus if it is still on the floor and occupied, or null. */
STATIC_OVL struct obj *
trapped_sarcophagus(struct trap *trap)
{
	struct obj *box = trap->statueid ? o_on(trap->statueid, fobj) : (struct obj *)0;

	return (box && box->where == OBJ_FLOOR && Is_real_container(box) && box->spe == 10) ? box : (struct obj *)0;
}

/* Bursts open secret and closed doors within a square of x,y. Returns how many the hero saw. */
STATIC_OVL int
burst_doors_around(int x, int y)
{
	int i, j, nseen = 0;

	for (i = x - 1; i <= x + 1; i++)
		for (j = y - 1; j <= y + 1; j++) {
			if (!isok(i, j))
				continue;
			if (levl[i][j].typ == SDOOR)
				cvt_sdoor_to_door(&levl[i][j]);
			if (!closed_door(i, j) || IS_BARS(i, j))
				continue;
			if (cansee(i, j))
				nseen++;
			levl[i][j].doormask = D_BROKEN;
			unblock_point(i, j);
			newsym(i, j);
		}
	return nseen;
}

/* Bursts open the doors around a sarcophagus trap, and sets off any linked traps that it triggers. Destroys the trap. */
STATIC_OVL void
use_up_sarcophagus_trap(struct trap *trap)
{
	struct primed_links primed;
	int ndoors = burst_doors_around(trap->tx, trap->ty);

	if (ndoors)
		pline("%s open!", ndoors == 1 ? "A door bursts" : "Doors burst");
	hear_trigger_delay(trap->tx, trap->ty);
	prime_linked_traps(&primed, trap, FALSE);
	deltrap(trap);
	resolve_linked_traps(&primed, PRIMED_BY_TRAP);
}

/* Uses up the sarcophagus trap under box, if any, without raising a mummy. For when its occupant has already been let
 * out. */
void
burial_opened(struct obj *box)
{
	struct trap *trap;

	for (trap = ftrap; trap; trap = trap->ntrap)
		if (trap->ttyp == SARCOPHAGUS_TRAP && trap->statueid == box->o_id)
			break;
	if (trap)
		use_up_sarcophagus_trap(trap);
}

/* Starts the linked traps triggered by the sarcophagus trap under box, if any. For when box is about to be destroyed; the
 * trap stays, and its mummy rises with the rest. */
void
burial_destroyed(struct obj *box)
{
	struct trap *trap;

	for (trap = ftrap; trap; trap = trap->ntrap)
		if (trap->ttyp == SARCOPHAGUS_TRAP && trap->statueid == box->o_id)
			break;
	if (!trap)
		return;
	hear_trigger_delay(trap->tx, trap->ty);
	schedule_linked_traps(trap);
}

/* Applies a sarcophagus trap's own effects, and sets off any linked traps that it triggers. Destroys the trap. */
void
set_off_sarcophagus_trap(struct trap *trap)
{
	struct obj *box = trapped_sarcophagus(trap);
	struct monst *mummy;

	if (box) {
		/* this also uses up the trap */
		disturb_burial(box, FALSE);
		return;
	}
	mummy = raise_buried_mummy(trap->tx, trap->ty);
	if (mummy && canspotmon(mummy))
		pline("%s rises from the dust!", Amonnam(mummy));
	use_up_sarcophagus_trap(trap);
}

/* Raises the mummies of all of the set's mummy and sarcophagus traps, and destroys every trap in the set. */
STATIC_OVL void
spring_ambush(struct linked_trap *set)
{
	struct trap_link *link;
	struct monst *mummy, *riser = (struct monst *)0;
	int ndoors = 0, nrisers = 0, nhordes = 0;

	for (link = set->effectors; link; link = link->next_in_set)
		if (link->trap->ttyp == SARCOPHAGUS_TRAP)
			ndoors += burst_doors_around(link->trap->tx, link->trap->ty);
	if (ndoors) {
		pline("%s open!", ndoors == 1 ? "A door bursts" : "Doors burst");
		vision_recalc(0);
	}

	/* destroying a trap removes its links */
	while (set->effectors) {
		struct trap *trap = set->effectors->trap;
		struct obj *box;
		int x = trap->tx, y = trap->ty;

		if (trap->ttyp == SARCOPHAGUS_TRAP) {
			if ((box = trapped_sarcophagus(trap))) {
				x = box->ox;
				y = box->oy;
				box->spe = 0;
				box->olocked = 0;
				box->owt = weight(box);
			}
			deltrap(trap);
			mummy = raise_buried_mummy(x, y);
			if (mummy && canspotmon(mummy)) {
				riser = mummy;
				nrisers++;
			}
		}
		else {
			if (trap->ttyp == MUMMY_TRAP) {
				if (cansee(x, y) && !(x == u.ux && y == u.uy))
					nhordes++;
				raise_trap_mummies(x, y, TRUE);
			}
			deltrap(trap);
		}
	}
	while (set->triggers)
		deltrap(set->triggers->trap);

	if (nrisers || nhordes)
		stop_occupation();
	if (nrisers == 1)
		pline("%s climbs out of a sarcophagus!", Amonnam(riser));
	else if (nrisers)
		pline("Mummies climb out of their sarcophagi!");
	if (nhordes)
		pline("Mummies suddenly appear!");
}

boolean
can_release_gas(struct trap *trap)
{
	int x = trap->tx + trap->shotdx, y = trap->ty + trap->shotdy;

	return trap->ttyp == GAS_TRAP && gas_can_enter(x, y) && !spreading_cloud_from(x, y);
}

void
release_trap_gas(struct trap *trap)
{
	int x = trap->tx + trap->shotdx, y = trap->ty + trap->shotdy;
	int tier = min(depth(&u.uz) / 15, 2);
	int turns = trap->fuse + 2;	/* other gases outlast volatile gas by two turns */

	if (!can_release_gas(trap))
		return;
	switch (trap->gas_type) {
	case GAS_VOLATILE:
		(void) create_explosive_cloud(x, y, 4 + tier, trap->fuse, trap->madeby_u);
		break;
	case GAS_STINKING:
		(void) create_spreading_cloud(x, y, AD_DRST, 4 + 2 * tier, turns, trap->madeby_u);
		break;
	case GAS_ACID:
		(void) create_spreading_cloud(x, y, AD_ACID, 6 + 2 * tier, turns, trap->madeby_u);
		break;
	case GAS_DRYING:
		(void) create_spreading_cloud(x, y, AD_DESC, 6 + 2 * tier, turns, trap->madeby_u);
		break;
	default:
		impossible("gas trap with unknown gas %d", (int) trap->gas_type);
		break;
	}
}

/* Releases the gas from all of the set's gas traps. */
STATIC_OVL void
release_linked_gas(struct linked_trap *set)
{
	struct trap_link *link;
	int nvents = 0;
	boolean visible = FALSE, nearby = FALSE;

	for (link = set->effectors; link; link = link->next_in_set) {
		struct trap *trap = link->trap;

		if (couldsee(trap->tx, trap->ty))
			nearby = TRUE;
		if (!can_release_gas(trap))
			continue;
		nvents++;
		if (cansee(trap->tx, trap->ty)) {
			seetrap(trap);
			visible = TRUE;
		}
	}

	if (visible) {
		stop_occupation();
		pline("Gas hisses out of %s!", nvents == 1 ? "a hidden vent" : "hidden vents");
	}
	else if (nearby)
		You_hear(nvents ? "a hissing sound." : "a loud click!");

	for (link = set->effectors; link; link = link->next_in_set)
		release_trap_gas(link->trap);
}

/* Sets off an arrow, dart or weapon trap in the direction that it faces, along with any linked traps that it triggers. */
void
set_off_aimed_trap(struct trap *trap)
{
	struct primed_links primed;
	struct volley_shot shot;
	struct trap shooter;

	prime_linked_traps(&primed, trap, FALSE);
	if (can_strike(trap))
		(void) spring_weapon_trap(trap, trap->tx + trap->shotdx, trap->ty + trap->shotdy);
	else if (load_shot(trap, &shot, &shooter)) {
		pline("%s shoots out!", An(xname(shot.ammo)));
		(void) projectile_volley((struct monst *)0, &shot, 1, HMON_PROJECTILE|HMON_FIRED|HMON_TRAP, FALSE);
	}
	else
		You_hear("a loud click!");
	resolve_linked_traps(&primed, PRIMED_BY_TRAP);
}

STATIC_OVL boolean
blocks_light(struct monst *mon)
{
	/* Not exactly transparent, but also don't block light. Not the same as being a light source generally. */
	if (mon->data->mlet == S_LIGHT || mon->data->mtyp == PM_LIGHT_ARCHON || mon->data->mtyp == PM_ANCIENT_OF_BLESSINGS)
		return FALSE;
	return !transparent_mon(mon);
}

/* True if mon doesn't block light or the beam is already dark. The hero's steed and rider count as part of the hero. */
boolean
passes_light_beam(struct monst *mon, struct trap *beam)
{
	if (dimness(beam->tx, beam->ty) > 0)
		return TRUE;
	if (mon == &youmonst && ((u.usteed && blocks_light(u.usteed)) || (u.urider && blocks_light(u.urider))))
		return FALSE;
	return !blocks_light(mon);
}

STATIC_OVL boolean
fills_light_beam(struct monst *mon)
{
	return mon && opaque(mon->data) && blocks_light(mon);
}

/* Is the light beam's square filled by a boulder or a creature that is large enough to block line of sight? */
STATIC_OVL boolean
light_beam_blocked(struct trap *beam)
{
	if (boulder_at(beam->tx, beam->ty) || fills_light_beam(m_at(beam->tx, beam->ty)))
		return TRUE;
	if (u.uswallow || beam->tx != u.ux || beam->ty != u.uy)
		return FALSE;
	return fills_light_beam(&youmonst) || fills_light_beam(u.usteed) || fills_light_beam(u.urider);
}

/* Timer callback: sets off a light beam if darkness is putting it out or something is still blocking it, and checks
 * again next turn. */
void
light_beam_check(genericptr_t arg, long timeout)
{
	struct trap *beam = (struct trap *) arg;
	struct primed_links primed;
	int x = beam->tx, y = beam->ty;
	boolean dark, was_blocked = beam->blocked;

	/* must come first, since setting it off can destroy it */
	(void) start_timer(1L, TIMER_TRAP, LIGHT_BEAM_CHECK, (genericptr_t)beam);

	/* when the hero arrives on the level, vision hasn't been recalculated for it yet */
	if (timeout < monstermoves || !(viz_array[y][x] & TEMP_LITMASK))
		return;
	if (beam->pure_effector)
		return;

	dark = dimness(x, y) > 0;
	beam->blocked = light_beam_blocked(beam);
	/* whatever has just entered the beam has already set it off */
	if (!dark && !(beam->blocked && was_blocked))
		return;

	prime_linked_traps(&primed, beam, FALSE);
	resolve_linked_traps(&primed, PRIMED_BY_TRAP);
}

/* Makes the linked traps that the trap triggers go off after their initial delay, or next turn if they have none. */
void
schedule_linked_traps(struct trap *trap)
{
	struct trap_link *link;

	for (link = trap->links; link; link = link->next_for_trap) {
		if (!link->is_trigger || linked_trap_busy(link->set))
			continue;
		link->set->repeat = 0;
		(void) start_timer(max(link->set->timing.initial_delay, 1), TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)link->set);
	}
}

/* Sets off a pressure plate, light beam, or web at x,y, where the boulder now is. May destroy the trap. */
void
boulder_sets_off_trap(struct obj *boulder, int x, int y)
{
	struct trap *trap;
	boolean tears;

	for (trap = ftrap; trap; trap = trap->ntrap)
		if (trap->tx == x && trap->ty == y && !trap->pure_effector
			&& (trap->ttyp == PRESSURE_PLATE || trap->ttyp == TRIPWIRE_WEB || trap->ttyp == WEB || (trap->ttyp == LIGHT_BEAM && dimness(x, y) <= 0))
		)
			break;
	if (!trap)
		return;

	struct primed_links primed;

	tears = trap->ttyp == TRIPWIRE_WEB
		|| (trap->ttyp == WEB && !Is_lolth_level(&u.uz) && !(u.specialSealsActive&SEAL_BLACK_WEB));
	prime_linked_traps(&primed, trap, TRUE);
	if (cansee(x, y)) {
		seetrap(trap);
		if (trap->ttyp == LIGHT_BEAM)
			pline("%s blocks a beam of light%s", The(xname(boulder)), trigger_message_suffix(x, y));
		else if (trap->ttyp == TRIPWIRE_WEB)
			pline("%s tears through a web of tripwires%s", The(xname(boulder)), trigger_message_suffix(x, y));
		else if (trap->ttyp == WEB)
			pline("%s %s a spider web%s", The(xname(boulder)), tears ? "tears through" : "rolls over",
				trap->links ? trigger_message_suffix(x, y) : ".");
		else
			pline("A pressure plate clicks beneath %s%s", the(xname(boulder)), trigger_message_suffix(x, y));
	}
	else if (trap->ttyp == PRESSURE_PLATE && distu(x, y) <= 8)
		You_hear("a click.");
	if (tears) {
		(void) delfloortrap(trap);
		newsym(x, y);
	}
	resolve_linked_traps(&primed, PRIMED_BY_TRAP|PRIMED_BY_SQUARE);
}

STATIC_OVL void
save_links(int fd, struct trap_link *links)
{
	struct trap_link *link;
	int nlinks = 0;

	for (link = links; link; link = link->next_in_set)
		nlinks++;
	bwrite(fd, (genericptr_t)&nlinks, sizeof(nlinks));

	for (link = links; link; link = link->next_in_set) {
		struct trap *trap;
		int position = 0;

		for (trap = ftrap; trap && trap != link->trap; trap = trap->ntrap)
			position++;
		bwrite(fd, (genericptr_t)&position, sizeof(position));
	}
}

/* Saves and/or frees the level's linked traps. Must come before the level's traps are saved or freed. */
void
save_linked_traps(int fd, int mode)
{
	struct linked_trap *set;

	if (perform_bwrite(mode)) {
		int nsets = 0;

		for (set = linked_traps; set; set = set->nlink)
			nsets++;
		bwrite(fd, (genericptr_t)&nsets, sizeof(nsets));

		for (set = linked_traps; set; set = set->nlink) {
			bwrite(fd, (genericptr_t)&set->type, sizeof(set->type));
			bwrite(fd, (genericptr_t)&set->timing, sizeof(set->timing));
			bwrite(fd, (genericptr_t)&set->repeat, sizeof(set->repeat));
			bwrite(fd, (genericptr_t)&set->last_fired, sizeof(set->last_fired));
			bwrite(fd, (genericptr_t)&set->timed, sizeof(set->timed));
			save_timers(set->timed, fd, mode);
			save_links(fd, set->triggers);
			save_links(fd, set->effectors);
		}
	}
	if (release_data(mode)) {
		while (linked_traps)
			free_linked_trap(linked_traps);
	}
}

STATIC_OVL void
rest_links(int fd, struct linked_trap *set, boolean is_trigger)
{
	struct trap_link *link;
	int nlinks, i;

	mread(fd, (genericptr_t)&nlinks, sizeof(nlinks));
	for (i = 0; i < nlinks; i++)
		add_link(set, (struct trap *)0, is_trigger);
	for (link = is_trigger ? set->triggers : set->effectors; link; link = link->next_in_set)
		mread(fd, (genericptr_t)&link->position, sizeof(link->position));
}

/* Restores the level's linked traps, except for which traps are in them.
 * relink_linked_traps() must be called once the level's traps have been restored.
 * If ghostly, elapsed is added to the times that they are due to go off. */
void
rest_linked_traps(int fd, boolean ghostly, long elapsed)
{
	int nsets, i;

	linked_traps = (struct linked_trap *)0;
	mread(fd, (genericptr_t)&nsets, sizeof(nsets));
	for (i = 0; i < nsets; i++) {
		struct linked_trap *set = make_linked_trap(0, (struct trap_timing *)0);

		mread(fd, (genericptr_t)&set->type, sizeof(set->type));
		mread(fd, (genericptr_t)&set->timing, sizeof(set->timing));
		mread(fd, (genericptr_t)&set->repeat, sizeof(set->repeat));
		mread(fd, (genericptr_t)&set->last_fired, sizeof(set->last_fired));
		if (ghostly)
			set->last_fired = 0L;
		/* only says whether there are timers to restore */
		mread(fd, (genericptr_t)&set->timed, sizeof(set->timed));
		if (set->timed)
			rest_timers(TIMER_LINKED_TRAP, (genericptr_t)set, set->timed, fd, ghostly, elapsed);
		rest_links(fd, set, TRUE);
		rest_links(fd, set, FALSE);
	}
}

STATIC_OVL void
relink_traps(struct trap_link *links, int ntraps)
{
	struct trap_link *link, *next;

	for (link = links; link; link = next) {
		struct trap *trap = ftrap;
		int i;

		next = link->next_in_set;
		/* restoring the level's traps reversed their order */
		for (i = ntraps - 1 - link->position; trap && i > 0; i--)
			trap = trap->ntrap;
		if (!trap || i < 0) {
			impossible("linked trap is missing trap %d of %d", link->position, ntraps);
			free_link(link);
			continue;
		}
		link->trap = trap;
		link->next_for_trap = trap->links;
		trap->links = link;
	}
}

/* Reconnects restored linked traps to the level's restored traps. */
void
relink_linked_traps(void)
{
	struct linked_trap *set, *next;
	struct trap *trap;
	int ntraps = 0;

	for (trap = ftrap; trap; trap = trap->ntrap)
		ntraps++;

	for (set = linked_traps; set; set = next) {
		next = set->nlink;
		relink_traps(set->triggers, ntraps);
		relink_traps(set->effectors, ntraps);
		free_if_spent(set);
	}
}
