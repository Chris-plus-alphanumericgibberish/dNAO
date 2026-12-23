/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "lev.h"

#define SHOOTING_TRAP_RANGE	(2*BOLT_LIM)

STATIC_DCL void FDECL(add_link, (struct linked_trap *, struct trap *, boolean));
STATIC_DCL void FDECL(free_link, (struct trap_link *));
STATIC_DCL void FDECL(free_linked_trap, (struct linked_trap *));
STATIC_DCL void FDECL(free_if_spent, (struct linked_trap *));
STATIC_DCL void FDECL(prime_triggered_by, (struct primed_links *, struct trap *, int));
STATIC_DCL boolean FDECL(linked_trap_in_progress, (struct linked_trap *));
STATIC_DCL void FDECL(activate_linked_trap, (struct linked_trap *));
STATIC_DCL void FDECL(set_off_linked_trap, (struct linked_trap *, long));
STATIC_DCL boolean FDECL(can_shoot, (struct trap *));
STATIC_DCL boolean FDECL(load_shot, (struct trap *, struct volley_shot *, struct trap *));
STATIC_DCL void FDECL(fire_shooting_traps, (struct linked_trap *));
STATIC_DCL void FDECL(release_linked_gas, (struct linked_trap *));
STATIC_DCL void FDECL(save_links, (int, struct trap_link *));
STATIC_DCL void FDECL(rest_links, (int, struct linked_trap *, boolean));
STATIC_DCL void FDECL(relink_traps, (struct trap_link *, int));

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

/* Is the linked trap waiting to go off, going off, or still affecting the level? */
STATIC_OVL boolean
linked_trap_in_progress(struct linked_trap *set)
{
	struct trap_link *link;

	if (set->timed || set->firing)
		return TRUE;
	if (set->type == LINK_GAS) {
		for (link = set->effectors; link; link = link->next_in_set)
			if (explosive_cloud_from(link->trap->tx + link->trap->shotdx, link->trap->ty + link->trap->shotdy))
				return TRUE;
	}
	return FALSE;
}

/* Returns the end of a message about a pressure plate at x,y clicking, which hints at what it does. */
const char *
plate_click_suffix(int x, int y)
{
	struct trap *trap;
	struct trap_link *link;
	boolean linked = FALSE, delayed = FALSE;
	int sound = DELAY_SOUND_GRINDING;

	for (trap = ftrap; trap; trap = trap->ntrap) {
		if (trap->tx != x || trap->ty != y || trap->pure_effector)
			continue;
		for (link = trap->links; link; link = link->next_for_trap) {
			if (!link->is_trigger)
				continue;
			linked = TRUE;
			if (linked_trap_in_progress(link->set))
				continue;
			if (!link->set->timing.initial_delay)
				return "!";
			delayed = TRUE;
			sound = link->set->timing.delay_sound;
		}
	}
	if (!delayed)
		return linked ? "." : ", but nothing happens.";
	return sound == DELAY_SOUND_HISSING ? ", and a faint hissing starts!" : ", and something starts grinding in the walls!";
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

/* Sets off a linked trap, after its initial delay if it has one. Does nothing if it is already in progress. */
STATIC_OVL void
activate_linked_trap(struct linked_trap *set)
{
	/* its own effects can set off its triggers */
	if (linked_trap_in_progress(set))
		return;

	set->repeat = 0;
	if (set->timing.initial_delay)
		(void) start_timer((long)set->timing.initial_delay, TIMER_LINKED_TRAP, LINKED_TRAP_FIRE, (genericptr_t)set);
	else
		set_off_linked_trap(set, monstermoves);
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

/* Sets off the current level's linked traps that were due by the given turn, in the order that they were due. */
void
run_elapsed_linked_traps(long until)
{
	struct linked_trap *set, *next;
	long timeout;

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
	for (;;) {
		switch (set->type) {
		case LINK_VOLLEY:
			fire_shooting_traps(set);
			break;
		case LINK_GAS:
			release_linked_gas(set);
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
}

STATIC_OVL boolean
can_shoot(struct trap *trap)
{
	int x = trap->tx + trap->shotdx, y = trap->ty + trap->shotdy;

	if ((trap->ttyp != ARROW_TRAP && trap->ttyp != DART_TRAP) || !trap->ammo)
		return FALSE;
	if (!trap->shotdx && !trap->shotdy)
		return TRUE;
	return isok(x, y) && ZAP_POS(levl[x][y].typ) && (!closed_door(x, y) || IS_BARS(x, y));
}

/* Takes a projectile out of the trap and fills in shot and shooter to shoot it. Returns FALSE if the trap can't shoot. */
STATIC_OVL boolean
load_shot(struct trap *trap, struct volley_shot *shot, struct trap *shooter)
{
	struct obj *ammo;

	if (!can_shoot(trap))
		return FALSE;

	ammo = trap->ammo;
	if (ammo->quan > 1L)
		ammo = splitobj(ammo, 1L);
	extract_nobj(ammo, &trap->ammo);
	ammo->otrap = (struct trap *)0;

	/* a copy, because the volley may destroy the real one */
	*shooter = *trap;
	shooter->ntrap = (struct trap *)0;
	shooter->ammo = (struct obj *)0;
	shooter->links = (struct trap_link *)0;

	(void) memset((genericptr_t)shot, 0, sizeof(struct volley_shot));
	shot->ammo = ammo;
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

boolean
can_release_gas(struct trap *trap)
{
	int x = trap->tx + trap->shotdx, y = trap->ty + trap->shotdy;

	return trap->ttyp == GAS_TRAP && gas_can_enter(x, y) && !explosive_cloud_from(x, y);
}

void
release_trap_gas(struct trap *trap)
{
	int dice = 4 + min(depth(&u.uz) / 15, 2);

	if (can_release_gas(trap))
		(void) create_explosive_cloud(trap->tx + trap->shotdx, trap->ty + trap->shotdy, dice, trap->fuse, trap->madeby_u);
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

/* Sets off an arrow or dart trap in its fire direction, along with any linked traps that it triggers. */
void
set_off_shooting_trap(struct trap *trap)
{
	struct primed_links primed;
	struct volley_shot shot;
	struct trap shooter;

	prime_linked_traps(&primed, trap, FALSE);
	if (load_shot(trap, &shot, &shooter)) {
		pline("%s shoots out!", An(xname(shot.ammo)));
		(void) projectile_volley((struct monst *)0, &shot, 1, HMON_PROJECTILE|HMON_FIRED|HMON_TRAP, FALSE);
	}
	else
		You_hear("a loud click!");
	resolve_linked_traps(&primed, PRIMED_BY_TRAP);
}

/* Sets off any pressure plates at x,y, where the boulder now is. */
void
boulder_presses_plates(struct obj *boulder, int x, int y)
{
	struct trap *trap;

	for (trap = ftrap; trap; trap = trap->ntrap)
		if (trap->tx == x && trap->ty == y && trap->ttyp == PRESSURE_PLATE && !trap->pure_effector)
			break;
	if (!trap)
		return;

	struct primed_links primed;

	prime_linked_traps(&primed, trap, TRUE);
	if (cansee(x, y)) {
		seetrap(trap);
		pline("A pressure plate clicks beneath %s%s", the(xname(boulder)), plate_click_suffix(x, y));
	}
	else if (distu(x, y) <= 8)
		You_hear("a click.");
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
