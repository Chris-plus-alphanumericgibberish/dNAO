/*	SCCS Id: @(#)region.c	3.4	2002/10/15	*/
/* Copyright (c) 1996 by Jean-Christophe Collet	 */
/* NetHack may be freely redistributed.  See license for details. */

#pragma clang diagnostic ignored "-Wint-to-void-pointer-cast"

#include "hack.h"
#include "lev.h"
#include "xhity.h"

/*
 * This should really go into the level structure, but
 * I'll start here for ease. It *WILL* move into the level
 * structure eventually.
 */

static NhRegion **regions;
static int n_regions = 0;
static int max_regions = 0;
static long elapsed_turns = 0;	/* turns the level still has to catch up on */

#define NO_CALLBACK (-1)

boolean FDECL(inside_generic_cloud, (genericptr,genericptr));
boolean FDECL(expire_generic_cloud, (genericptr,genericptr));
boolean FDECL(inside_gas_cloud, (genericptr,genericptr));
boolean FDECL(expire_gas_cloud, (genericptr,genericptr));
boolean FDECL(inside_fog_cloud, (genericptr,genericptr));
boolean FDECL(expire_fog_cloud, (genericptr,genericptr));
boolean FDECL(inside_dust_cloud, (genericptr,genericptr));
boolean FDECL(expire_dust_cloud, (genericptr,genericptr));
boolean FDECL(inside_rect, (NhRect *,int,int));
boolean FDECL(inside_region, (NhRegion *,int,int));
NhRegion *FDECL(create_region, (NhRect *,int));
void FDECL(add_rect_to_reg, (NhRegion *,NhRect *));
void FDECL(add_mon_to_reg, (NhRegion *,struct monst *));
void FDECL(remove_mon_from_reg, (NhRegion *,struct monst *));
boolean FDECL(mon_in_region, (NhRegion *,struct monst *));

#if 0
NhRegion *FDECL(clone_region, (NhRegion *));
#endif
void FDECL(free_region, (NhRegion *));
void FDECL(add_region, (NhRegion *));
void FDECL(remove_region, (NhRegion *));

#if 0
void FDECL(replace_mon_regions, (struct monst *,struct monst *));
void FDECL(remove_mon_from_regions, (struct monst *));
NhRegion *FDECL(create_msg_region, (XCHAR_P,XCHAR_P,XCHAR_P,XCHAR_P,
				    const char *,const char *));
boolean FDECL(enter_force_field, (genericptr,genericptr));
NhRegion *FDECL(create_force_field, (XCHAR_P,XCHAR_P,int,int));
#endif

static void FDECL(reset_region_mids, (NhRegion *));

static callback_proc callbacks[] = {
#define INSIDE_GENERIC_CLOUD 0
    inside_generic_cloud,
#define EXPIRE_GENERIC_CLOUD 1
    expire_generic_cloud,
#define INSIDE_DUST_CLOUD 2
    inside_dust_cloud,
#define EXPIRE_DUST_CLOUD 3
    expire_dust_cloud
};

/* Should be inlined. */
boolean
inside_rect(r, x, y)
NhRect *r;
int x, y;
{
    return (x >= r->lx && x <= r->hx && y >= r->ly && y <= r->hy);
}

/*
 * Check if a point is inside a region.
 */
boolean
inside_region(reg, x, y)
NhRegion *reg;
int x, y;
{
    int i;

    if (reg == NULL || !inside_rect(&(reg->bounding_box), x, y))
	return FALSE;
    for (i = 0; i < reg->nrects; i++)
	if (inside_rect(&(reg->rects[i]), x, y))
	    return TRUE;
    return FALSE;
}

/*
 * Create a region. It does not activate it.
 */
NhRegion *
create_region(rects, nrect)
NhRect *rects;
int nrect;
{
    int i;
    NhRegion *reg;

    reg = (NhRegion *) alloc(sizeof (NhRegion));
    /* Determines bounding box */
    if (nrect > 0) {
	reg->bounding_box = rects[0];
    } else {
	reg->bounding_box.lx = 99;
	reg->bounding_box.ly = 99;
	reg->bounding_box.hx = 0;
	reg->bounding_box.hy = 0;
    }
    reg->nrects = nrect;
    reg->rects = nrect > 0 ? (NhRect *)alloc((sizeof (NhRect)) * nrect) : NULL;
    for (i = 0; i < nrect; i++) {
	if (rects[i].lx < reg->bounding_box.lx)
	    reg->bounding_box.lx = rects[i].lx;
	if (rects[i].ly < reg->bounding_box.ly)
	    reg->bounding_box.ly = rects[i].ly;
	if (rects[i].hx > reg->bounding_box.hx)
	    reg->bounding_box.hx = rects[i].hx;
	if (rects[i].hy > reg->bounding_box.hy)
	    reg->bounding_box.hy = rects[i].hy;
	reg->rects[i] = rects[i];
    }
    reg->ttl = -1;		/* Defaults */
    reg->attach_2_u = FALSE;
    reg->attach_2_m = 0;
    /* reg->attach_2_o = NULL; */
    reg->enter_msg = NULL;
    reg->leave_msg = NULL;
    reg->expire_f = NO_CALLBACK;
    reg->enter_f = NO_CALLBACK;
    reg->can_enter_f = NO_CALLBACK;
    reg->leave_f = NO_CALLBACK;
    reg->can_leave_f = NO_CALLBACK;
    reg->inside_f = NO_CALLBACK;
    clear_hero_inside(reg);
    clear_heros_fault(reg);
    reg->n_monst = 0;
    reg->max_monst = 0;
    reg->monsters = NULL;
    reg->arg.damage = 0;
    reg->arg.adtyp = AD_PHYS;
    reg->spreads = FALSE;
    reg->explosive = FALSE;
    reg->blast_dice = 0;
    reg->blast_adtyp = AD_PHYS;
    return reg;
}

/*
 * Add rectangle to region.
 */
void
add_rect_to_reg(reg, rect)
NhRegion *reg;
NhRect *rect;
{
    NhRect *tmp_rect;

    tmp_rect = (NhRect *) alloc(sizeof (NhRect) * (reg->nrects + 1));
    if (reg->nrects > 0) {
	(void) memcpy((genericptr_t) tmp_rect, (genericptr_t) reg->rects,
		      (sizeof (NhRect) * reg->nrects));
	free((genericptr_t) reg->rects);
    }
    tmp_rect[reg->nrects] = *rect;
    reg->nrects++;
    reg->rects = tmp_rect;
    /* Update bounding box if needed */
    if (reg->bounding_box.lx > rect->lx)
	reg->bounding_box.lx = rect->lx;
    if (reg->bounding_box.ly > rect->ly)
	reg->bounding_box.ly = rect->ly;
    if (reg->bounding_box.hx < rect->hx)
	reg->bounding_box.hx = rect->hx;
    if (reg->bounding_box.hy < rect->hy)
	reg->bounding_box.hy = rect->hy;
}

/*
 * Add a monster to the region
 */
void
add_mon_to_reg(reg, mon)
NhRegion *reg;
struct monst *mon;
{
    int i;
    unsigned *tmp_m;

    if (reg->max_monst <= reg->n_monst) {
	tmp_m = (unsigned *)
		    alloc(sizeof (unsigned) * (reg->max_monst + MONST_INC));
	if (reg->max_monst > 0) {
	    for (i = 0; i < reg->max_monst; i++)
		tmp_m[i] = reg->monsters[i];
	    free((genericptr_t) reg->monsters);
	}
	reg->monsters = tmp_m;
	reg->max_monst += MONST_INC;
    }
    reg->monsters[reg->n_monst++] = mon->m_id;
}

/*
 * Remove a monster from the region list (it left or died...)
 */
void
remove_mon_from_reg(reg, mon)
NhRegion *reg;
struct monst *mon;
{
    register int i;

    for (i = 0; i < reg->n_monst; i++)
	if (reg->monsters[i] == mon->m_id) {
	    reg->n_monst--;
	    reg->monsters[i] = reg->monsters[reg->n_monst];
	    return;
	}
}

/*
 * Check if a monster is inside the region.
 * It's probably quicker to check with the region internal list
 * than to check for coordinates.
 */
boolean
mon_in_region(reg, mon)
NhRegion *reg;
struct monst *mon;
{
    int i;

    for (i = 0; i < reg->n_monst; i++)
	if (reg->monsters[i] == mon->m_id)
	    return TRUE;
    return FALSE;
}

#if 0
/* not yet used */

/*
 * Clone (make a standalone copy) the region.
 */
NhRegion *
clone_region(reg)
NhRegion *reg;
{
    NhRegion *ret_reg;

    ret_reg = create_region(reg->rects, reg->nrects);
    ret_reg->ttl = reg->ttl;
    ret_reg->attach_2_u = reg->attach_2_u;
    ret_reg->attach_2_m = reg->attach_2_m;
 /* ret_reg->attach_2_o = reg->attach_2_o; */
    ret_reg->expire_f = reg->expire_f;
    ret_reg->enter_f = reg->enter_f;
    ret_reg->can_enter_f = reg->can_enter_f;
    ret_reg->leave_f = reg->leave_f;
    ret_reg->can_leave_f = reg->can_leave_f;
    ret_reg->player_flags = reg->player_flags;	/* set/clear_hero_inside,&c*/
    ret_reg->n_monst = reg->n_monst;
    if (reg->n_monst > 0) {
	ret_reg->monsters = (unsigned *)
				alloc((sizeof (unsigned)) * reg->n_monst);
	(void) memcpy((genericptr_t) ret_reg->monsters, (genericptr_t) reg->monsters,
		      sizeof (unsigned) * reg->n_monst);
    } else
	ret_reg->monsters = NULL;
    return ret_reg;
}

#endif	/*0*/

/*
 * Free mem from region.
 */
void
free_region(reg)
NhRegion *reg;
{
    if (reg) {
	if (reg->rects)
	    free((genericptr_t) reg->rects);
	if (reg->monsters)
	    free((genericptr_t) reg->monsters);
	free((genericptr_t) reg);
    }
}

/*
 * Add a region to the list.
 * This actually activates the region.
 */
void
add_region(reg)
NhRegion *reg;
{
    NhRegion **tmp_reg;
    int i, j;

    if (max_regions <= n_regions) {
	tmp_reg = regions;
	regions = (NhRegion **)alloc(sizeof (NhRegion *) * (max_regions + 10));
	if (max_regions > 0) {
	    (void) memcpy((genericptr_t) regions, (genericptr_t) tmp_reg,
			  max_regions * sizeof (NhRegion *));
	    free((genericptr_t) tmp_reg);
	}
	max_regions += 10;
    }
    regions[n_regions] = reg;
    n_regions++;
    /* Check for monsters inside the region */
    for (i = reg->bounding_box.lx; i <= reg->bounding_box.hx; i++)
	for (j = reg->bounding_box.ly; j <= reg->bounding_box.hy; j++) {
	    /* Some regions can cross the level boundaries */
	    if (!isok(i,j))
		continue;
	    if (MON_AT(i, j) && inside_region(reg, i, j))
		add_mon_to_reg(reg, level.monsters[i][j]);
	    if (reg->visible && cansee(i, j))
		newsym(i, j);
	}
    /* Check for player now... */
    if (inside_region(reg, u.ux, u.uy)) 
	set_hero_inside(reg);
    else
	clear_hero_inside(reg);
}

/*
 * Remove a region from the list & free it.
 */
void
remove_region(reg)
NhRegion *reg;
{
    register int i, x, y;

    for (i = 0; i < n_regions; i++)
	if (regions[i] == reg)
	    break;
    if (i == n_regions)
	return;

    /* Must come before the screen update, so that it isn't redrawn */
    regions[i] = regions[n_regions - 1];
    regions[n_regions - 1] = (NhRegion *) 0;
    n_regions--;

    /* Update screen if necessary */
    if (reg->visible)
	for (x = reg->bounding_box.lx; x <= reg->bounding_box.hx; x++)
	    for (y = reg->bounding_box.ly; y <= reg->bounding_box.hy; y++)
		if (isok(x,y) && inside_region(reg, x, y) && cansee(x, y))
		    newsym(x, y);

    free_region(reg);
}

/*
 * Remove all regions and clear all related data (This must be down
 * when changing level, for instance).
 */
void
clear_regions()
{
    register int i;

    for (i = 0; i < n_regions; i++)
	free_region(regions[i]);
    n_regions = 0;
    if (max_regions > 0)
	free((genericptr_t) regions);
    max_regions = 0;
    regions = NULL;
}

boolean
gas_can_enter(int x, int y)
{
	return isok(x, y) && ZAP_POS(levl[x][y].typ) && (!closed_door(x, y) || IS_BARS(x, y));
}

/* Makes any explosive clouds at x,y due to explode. Returns TRUE if any of them weren't already. */
boolean
ignite_explosive_clouds(int x, int y)
{
	int i;
	boolean ignited = FALSE;

	for (i = 0; i < n_regions; i++)
		if (regions[i]->explosive && regions[i]->ttl != 0 && inside_region(regions[i], x, y)) {
			regions[i]->ttl = 0;
			ignited = TRUE;
		}
	return ignited;
}

/* Ignites any explosive clouds at x,y if damage type adtyp can. */
void
ignite_clouds_with_adtyp(int x, int y, int adtyp)
{
	const char *what;

	switch (adtyp) {
	case AD_FIRE:
	case AD_EFIR:
	case AD_MADF:
	case AD_SFLM:
		what = "flames ignite";
		break;
	case AD_ELEC:
	case AD_EELC:
		what = "lightning ignites";
		break;
	default:
		return;
	}
	if (ignite_explosive_clouds(x, y) && cansee(x, y))
		pline_The("%s the gas!", what);
}

/* Ignites any explosive clouds at x,y with the burning object obj. */
static void
ignite_clouds_with_obj(struct obj *obj, int x, int y)
{
	char buf[BUFSZ];

	if (!ignite_explosive_clouds(x, y) || !cansee(x, y) || (mcarried(obj) && !canseemon(obj->ocarry)))
		return;
	pline("%s lit %s %s the gas!", Shk_Your(buf, obj),
		carried(obj) ? cxname(obj) : distant_name(obj, cxname), otense(obj, "ignite"));
}

/* Ignites the explosive cloud if any of it is over burning terrain. */
static void
ignite_cloud_over_terrain(NhRegion *reg)
{
	int i, x, y;

	for (i = 0; i < reg->nrects; i++)
		for (x = reg->rects[i].lx; x <= reg->rects[i].hx; x++)
			for (y = reg->rects[i].ly; y <= reg->rects[i].hy; y++)
				if ((is_lava(x, y) || IS_FORGE(levl[x][y].typ))
					&& ignite_explosive_clouds(x, y) && cansee(x, y)
				)
					pline_The("%s ignites the gas!", is_lava(x, y) ? "lava" : "forge");
}

static void
ignite_clouds_at_flames(void)
{
	struct monst *mtmp;
	xchar x, y;
	int i;

	for (i = 0; i < n_regions && !regions[i]->explosive; i++)
		;
	if (i == n_regions)
		return;

	for_each_open_flame_light_source(ignite_clouds_with_obj);
	for (mtmp = fmon; mtmp; mtmp = mtmp->nmon)
		if (open_flames_mon(mtmp) && get_mon_location(mtmp, &x, &y, 0)
			&& ignite_explosive_clouds(x, y) && cansee(x, y) && canseemon(mtmp)
		)
			pline("%s ignites the gas!", Monnam(mtmp));
	if (open_flames_mon(&youmonst) && !u.uswallow && ignite_explosive_clouds(u.ux, u.uy))
		You("ignite the gas!");
	for (i = 0; i < n_regions; i++)
		if (regions[i]->explosive)
			ignite_cloud_over_terrain(regions[i]);
}

/* Is any part of the region within dist of a marked location? */
static boolean
region_near_marked(NhRegion *reg, char marked[COLNO][ROWNO], int dist)
{
	int i, x, y;

	for (i = 0; i < reg->nrects; i++)
		for (x = reg->rects[i].lx - dist; x <= reg->rects[i].hx + dist; x++)
			for (y = reg->rects[i].ly - dist; y <= reg->rects[i].hy + dist; y++)
				if (isok(x, y) && marked[x][y])
					return TRUE;
	return FALSE;
}

/* Removes an explosive cloud and explodes it, along with any others that should join the explosion. */
static void
explode_cloud(NhRegion *reg, int dest)
{
	char marked[COLNO][ROWNO];
	coord *squares;
	int i, x, y, n = 0, dice = 0;
	int cx = reg->rx, cy = reg->ry, adtyp = reg->blast_adtyp;
	boolean yours = heros_fault(reg);

	(void) memset((genericptr_t)marked, 0, sizeof(marked));
	while (reg) {
		for (i = 0; i < reg->nrects; i++)
			for (x = reg->rects[i].lx; x <= reg->rects[i].hx; x++)
				for (y = reg->rects[i].ly; y <= reg->rects[i].hy; y++)
					if (isok(x, y) && !marked[x][y]) {
						marked[x][y] = TRUE;
						n++;
					}
		dice = max(dice, reg->blast_dice);
		remove_region(reg);

		reg = (NhRegion *) 0;
		/* clouds that are also due join if the blasts would overlap */
		for (i = 0; i < n_regions && !reg; i++)
			if (regions[i]->explosive && regions[i]->blast_adtyp == adtyp
				&& region_near_marked(regions[i], marked, regions[i]->ttl == 0 ? 2 : 1)
			)
				reg = regions[i];
	}
	if (!n)
		return;

	squares = (coord *) alloc(n * sizeof(coord));
	i = 0;
	for (x = 0; x < COLNO; x++)
		for (y = 0; y < ROWNO; y++)
			if (marked[x][y]) {
				squares[i].x = x;
				squares[i].y = y;
				i++;
			}
	explode_around_squares(squares, n, cx, cy, adtyp, GAS_EXPLODE, d(dice, 6), adtyp_expl_color(adtyp), dest, yours);
	free((genericptr_t)squares);
}

/* Explodes the explosive clouds that have run out of time or been ignited. dest: 1 = silent, 2 = remote, 4 = no sound */
static void
explode_due_clouds(int dest)
{
	int i = 0;

	while (i < n_regions) {
		if (regions[i]->explosive && regions[i]->ttl == 0) {
			explode_cloud(regions[i], dest);
			i = 0;	/* exploding changes the list */
		}
		else
			i++;
	}
}

/* except may be null */
static boolean
hero_in_explosive_cloud(NhRegion *except)
{
	int i;

	for (i = 0; i < n_regions; i++)
		if (regions[i] != except && regions[i]->explosive && hero_inside(regions[i]))
			return TRUE;
	return FALSE;
}

/* Notifies the hero that they are now in the explosive cloud. */
static void
gas_envelops_hero(NhRegion *reg)
{
	if (hero_in_explosive_cloud(reg))
		return;
	You("are enveloped in a cloud of volatile gas!");
	stop_occupation();
	nomul(0, NULL);
}

/* Explodes the gas at once if the hero is in it and there is a flame in it. */
void
explode_lit_gas_around_hero(void)
{
	if (!hero_in_explosive_cloud((NhRegion *) 0))
		return;
	ignite_clouds_at_flames();
	explode_due_clouds(0);
}

/* Gives the message and effects of the hero entering the region, or it reaching them. */
static void
hero_enters_region(NhRegion *reg)
{
	int f_indx = reg->enter_f;

	if (reg->enter_msg != NULL)
		pline1(reg->enter_msg);
	if (reg->explosive)
		gas_envelops_hero(reg);
	if (f_indx != NO_CALLBACK)
		(void) (*callbacks[f_indx])(reg, (genericptr_t) 0);
}

/* Spreads the cloud into every open location orthogonally next to it. */
static void
spread_cloud(NhRegion *reg)
{
	static const schar dirs[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
	int i, dir, x, y, oldrects = reg->nrects;
	boolean was_inside = !!hero_inside(reg);
	NhRect old, new;

	/* adding locations reallocates rects, and they mustn't spread again themselves */
	for (i = 0; i < oldrects; i++) {
		old = reg->rects[i];
		for (x = old.lx; x <= old.hx; x++)
			for (y = old.ly; y <= old.hy; y++)
				for (dir = 0; dir < 4; dir++) {
					new.lx = new.hx = x + dirs[dir][0];
					new.ly = new.hy = y + dirs[dir][1];
					if (!gas_can_enter(new.lx, new.ly) || inside_region(reg, new.lx, new.ly))
						continue;
					add_rect_to_reg(reg, &new);
					if (MON_AT(new.lx, new.ly) && !mon_in_region(reg, level.monsters[new.lx][new.ly]))
						add_mon_to_reg(reg, level.monsters[new.lx][new.ly]);
					if (new.lx == u.ux && new.ly == u.uy)
						set_hero_inside(reg);
					if (cansee(new.lx, new.ly))
						newsym(new.lx, new.ly);
				}
	}
	if (!was_inside && hero_inside(reg))
		hero_enters_region(reg);
}

/* Runs the explosive and spreading clouds for one turn. Only ages the explosive ones.
 * dest: 1 = silent, 2 = remote, 4 = no sound */
static void
run_clouds(int dest)
{
	int i;

	for (i = 0; i < n_regions; i++)
		if (regions[i]->explosive && regions[i]->ttl > 0)
			regions[i]->ttl--;
	ignite_clouds_at_flames();
	explode_due_clouds(dest);

	for (i = 0; i < n_regions; i++)
		if (regions[i]->spreads && regions[i]->ttl != 0)
			spread_cloud(regions[i]);
	ignite_clouds_at_flames();
	explode_due_clouds(dest);
}

/* Runs clouds and linked traps for the turns that the hero was off the level. Call after loading the level, but before
 * placing the hero. */
void
run_elapsed_clouds_and_traps(void)
{
	int i;

	for (; elapsed_turns > 0; elapsed_turns--) {
		/* the traps can release more gas */
		run_elapsed_linked_traps(monstermoves - elapsed_turns + 1);
		run_clouds(1|2);
		for (i = n_regions - 1; i >= 0; i--) {
			if (!regions[i]->spreads || regions[i]->explosive)
				continue;
			if (regions[i]->ttl == 0)
				remove_region(regions[i]);
			else if (regions[i]->ttl > 0)
				regions[i]->ttl--;
		}
	}
	run_elapsed_linked_traps(monstermoves);
}

/* Is there still a spreading cloud that was released at x,y? */
boolean
spreading_cloud_from(int x, int y)
{
	int i;

	for (i = 0; i < n_regions; i++)
		if (regions[i]->spreads && regions[i]->rx == x && regions[i]->ry == y)
			return TRUE;
	return FALSE;
}

/*
 * This function is called every turn.
 * It makes the regions age, if necessary and calls the appropriate
 * callbacks when needed.
 */
void
run_regions()
{
    register int i, j, k;
    int f_indx;

    run_clouds(0);

    /* End of life ? */
    /* Do it backward because the array will be modified */
    for (i = n_regions - 1; i >= 0; i--) {
	if (regions[i]->ttl == 0) {
	    if ((f_indx = regions[i]->expire_f) == NO_CALLBACK ||
		(*callbacks[f_indx])(regions[i], (genericptr_t) 0))
		remove_region(regions[i]);
	}
    }

    /* Process remaining regions */
    for (i = 0; i < n_regions; i++) {
	/* Make the region age */
	if (regions[i]->ttl > 0 && !regions[i]->explosive)
	    regions[i]->ttl--;
	/* Check if player is inside region */
	f_indx = regions[i]->inside_f;
	if (f_indx != NO_CALLBACK && hero_inside(regions[i]))
	    (void) (*callbacks[f_indx])(regions[i], (genericptr_t) 0);
	/* Check if any monster is inside region */
	if (f_indx != NO_CALLBACK) {
	    for (j = 0; j < regions[i]->n_monst; j++) {
		struct monst *mtmp = find_mid(regions[i]->monsters[j], FM_FMON);

		if (!mtmp || mtmp->mhp <= 0 ||
				(*callbacks[f_indx])(regions[i], mtmp)) {
		    /* The monster died, remove it from list */
		    k = (regions[i]->n_monst -= 1);
		    regions[i]->monsters[j] = regions[i]->monsters[k];
		    regions[i]->monsters[k] = 0;
		    --j;    /* current slot has been reused; recheck it next */
		}
	    }
	}
    }
}

/*
 * Check if monster is in fog cloud
 */
boolean
In_fog_cloud(mon)
	struct monst *mon;
{
	register int i, j, k;
	/* Process regions */
	if(mon == &youmonst){
		for (i = 0; i < n_regions; i++) {
			/* Check if player is inside region */
			if ((regions[i]->arg.adtyp == AD_SLOW || regions[i]->arg.adtyp == AD_SLWC) && hero_inside(regions[i]))
			    return TRUE;
		}
	} else {
		for (i = 0; i < n_regions; i++) {
			/* Check if player is inside region */
			if ((regions[i]->arg.adtyp == AD_SLOW || regions[i]->arg.adtyp == AD_SLWC) && inside_region(regions[i], mon->mx, mon->my)){
			    return TRUE;
			}
		}
	}
	return FALSE;
}

/*
 * check whether player enters/leaves one or more regions.
 */
boolean
in_out_region(x, y)
xchar
    x, y;
{
    int i, f_indx;

    /* First check if we can do the move */
    for (i = 0; i < n_regions; i++) {
	if (inside_region(regions[i], x, y)
	    && !hero_inside(regions[i]) && !regions[i]->attach_2_u) {
	    if ((f_indx = regions[i]->can_enter_f) != NO_CALLBACK)
		if (!(*callbacks[f_indx])(regions[i], (genericptr_t) 0))
		    return FALSE;
	} else
	    if (hero_inside(regions[i])
		&& !inside_region(regions[i], x, y)
		&& !regions[i]->attach_2_u) {
	    if ((f_indx = regions[i]->can_leave_f) != NO_CALLBACK)
		if (!(*callbacks[f_indx])(regions[i], (genericptr_t) 0))
		    return FALSE;
	}
    }

    /* Callbacks for the regions we do leave */
    for (i = 0; i < n_regions; i++)
	if (hero_inside(regions[i]) &&
		!regions[i]->attach_2_u && !inside_region(regions[i], x, y)) {
	    clear_hero_inside(regions[i]);
	    if (regions[i]->leave_msg != NULL)
		pline1(regions[i]->leave_msg);
	    if ((f_indx = regions[i]->leave_f) != NO_CALLBACK)
		(void) (*callbacks[f_indx])(regions[i], (genericptr_t) 0);
	}

    /* Callbacks for the regions we do enter */
    for (i = 0; i < n_regions; i++)
	if (!hero_inside(regions[i]) &&
		!regions[i]->attach_2_u && inside_region(regions[i], x, y)) {
	    set_hero_inside(regions[i]);
	    hero_enters_region(regions[i]);
	}
    return TRUE;
}

boolean
check_stinking_cloud_region(x, y)
xchar x, y;
{
	int i;
    for (i = 0; i < n_regions; i++) {
		if (inside_region(regions[i], x, y) &&
			regions[i]->arg.adtyp == AD_DRST
		) {
			return TRUE;
		}
	}
	return FALSE;
}

boolean
check_solid_fog_region(x, y)
xchar x, y;
{
	int i;
    for (i = 0; i < n_regions; i++) {
		if ((regions[i]->arg.adtyp == AD_SLOW || regions[i]->arg.adtyp == AD_SLWC) &&
			inside_region(regions[i], x, y)
		) {
			return TRUE;
		}
	}
	return FALSE;
}

boolean
check_dust_cloud_region(x, y)
xchar x, y;
{
	int i;
    for (i = 0; i < n_regions; i++) {
		if (inside_region(regions[i], x, y) &&
			regions[i]->inside_f == INSIDE_DUST_CLOUD
		) {
			return TRUE;
		}
	}
	return FALSE;
}

/*
 * check wether a monster enters/leaves one or more region.
*/
boolean
m_in_out_region(mon, x, y)
struct monst *mon;
xchar x, y;
{
    int i, f_indx;

    /* First check if we can do the move */
    for (i = 0; i < n_regions; i++) {
	if (inside_region(regions[i], x, y) &&
		!mon_in_region(regions[i], mon) &&
		regions[i]->attach_2_m != mon->m_id) {
	    if ((f_indx = regions[i]->can_enter_f) != NO_CALLBACK)
		if (!(*callbacks[f_indx])(regions[i], mon))
		    return FALSE;
	} else if (mon_in_region(regions[i], mon) &&
		!inside_region(regions[i], x, y) &&
		regions[i]->attach_2_m != mon->m_id) {
	    if ((f_indx = regions[i]->can_leave_f) != NO_CALLBACK)
		if (!(*callbacks[f_indx])(regions[i], mon))
		    return FALSE;
	}
    }

    /* Callbacks for the regions we do leave */
    for (i = 0; i < n_regions; i++)
	if (mon_in_region(regions[i], mon) &&
		regions[i]->attach_2_m != mon->m_id &&
		!inside_region(regions[i], x, y)) {
	    remove_mon_from_reg(regions[i], mon);
	    if ((f_indx = regions[i]->leave_f) != NO_CALLBACK)
		(void) (*callbacks[f_indx])(regions[i], mon);
	}

    /* Callbacks for the regions we do enter */
    for (i = 0; i < n_regions; i++)
	if (!hero_inside(regions[i]) &&
		!regions[i]->attach_2_u && inside_region(regions[i], x, y)) {
	    add_mon_to_reg(regions[i], mon);
	    if ((f_indx = regions[i]->enter_f) != NO_CALLBACK)
		(void) (*callbacks[f_indx])(regions[i], mon);
	}
    return TRUE;
}

/*
 * Checks player's regions after a teleport for instance.
 */
void
update_player_regions()
{
    register int i;

    for (i = 0; i < n_regions; i++)
	if (!regions[i]->attach_2_u && inside_region(regions[i], u.ux, u.uy))
	    set_hero_inside(regions[i]);
	else
	    clear_hero_inside(regions[i]);
}

/*
 * Ditto for a specified monster.
 */
void
update_monster_region(mon)
struct monst *mon;
{
    register int i;

    for (i = 0; i < n_regions; i++) {
	if (inside_region(regions[i], mon->mx, mon->my)) {
	    if (!mon_in_region(regions[i], mon))
		add_mon_to_reg(regions[i], mon);
	} else {
	    if (mon_in_region(regions[i], mon))
		remove_mon_from_reg(regions[i], mon);
	}
    }
}

#if 0
/* not yet used */

/*
 * Change monster pointer in regions
 * This happens, for instance, when a monster grows and
 * need a new structure (internally that is).
 */
void
replace_mon_regions(monold, monnew)
struct monst *monold, *monnew;
{
    register int i;

    for (i = 0; i < n_regions; i++)
	if (mon_in_region(regions[i], monold)) {
	    remove_mon_from_reg(regions[i], monold);
	    add_mon_to_reg(regions[i], monnew);
	}
}

/*
 * Remove monster from all regions it was in (ie monster just died)
 */
void
remove_mon_from_regions(mon)
struct monst *mon;
{
    register int i;

    for (i = 0; i < n_regions; i++)
	if (mon_in_region(regions[i], mon))
	    remove_mon_from_reg(regions[i], mon);
}

#endif	/*0*/

/*
 * Check if a spot is under a visible region (eg: gas cloud).
 * Returns NULL if not, otherwise returns region.
 */
NhRegion *
visible_region_at(x, y)
xchar x, y;
{
    register int i;

    for (i = 0; i < n_regions; i++)
	if (inside_region(regions[i], x, y) && regions[i]->visible &&
		!m_at(x, y))
	    return regions[i];
    return (NhRegion *) 0;
}

void
show_region(reg, x, y)
NhRegion *reg;
xchar x, y;
{
    show_glyph(x, y, reg->glyph);
}

/**
 * save_regions :
 */
void
save_regions(fd, mode)
int fd;
int mode;
{
    int i, j;
    unsigned n;

    if (!perform_bwrite(mode)) goto skip_lots;

    bwrite(fd, (genericptr_t) &moves, sizeof (moves));	/* timestamp */
    bwrite(fd, (genericptr_t) &n_regions, sizeof (n_regions));
    for (i = 0; i < n_regions; i++) {
	bwrite(fd, (genericptr_t) &regions[i]->bounding_box, sizeof (NhRect));
	bwrite(fd, (genericptr_t) &regions[i]->nrects, sizeof (short));
	for (j = 0; j < regions[i]->nrects; j++)
	    bwrite(fd, (genericptr_t) &regions[i]->rects[j], sizeof (NhRect));
	bwrite(fd, (genericptr_t) &regions[i]->attach_2_u, sizeof (boolean));
	n = 0;
	bwrite(fd, (genericptr_t) &regions[i]->attach_2_m, sizeof (unsigned));
	bwrite(fd, (genericptr_t) &regions[i]->rx, sizeof (int));
	bwrite(fd, (genericptr_t) &regions[i]->ry, sizeof (int));
	n = regions[i]->enter_msg != NULL ? strlen(regions[i]->enter_msg) : 0;
	bwrite(fd, (genericptr_t) &n, sizeof n);
	if (n > 0)
	    bwrite(fd, (genericptr_t) regions[i]->enter_msg, n);
	n = regions[i]->leave_msg != NULL ? strlen(regions[i]->leave_msg) : 0;
	bwrite(fd, (genericptr_t) &n, sizeof n);
	if (n > 0)
	    bwrite(fd, (genericptr_t) regions[i]->leave_msg, n);
	bwrite(fd, (genericptr_t) &regions[i]->ttl, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->expire_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->can_enter_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->enter_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->can_leave_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->leave_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->inside_f, sizeof (short));
	bwrite(fd, (genericptr_t) &regions[i]->player_flags, sizeof (boolean));
	bwrite(fd, (genericptr_t) &regions[i]->n_monst, sizeof (short));
	for (j = 0; j < regions[i]->n_monst; j++)
	    bwrite(fd, (genericptr_t) &regions[i]->monsters[j],
	     sizeof (unsigned));
	bwrite(fd, (genericptr_t) &regions[i]->visible, sizeof (boolean));
	bwrite(fd, (genericptr_t) &regions[i]->glyph, sizeof (int));
	bwrite(fd, (genericptr_t) &regions[i]->arg, sizeof (struct region_arg));
	bwrite(fd, (genericptr_t) &regions[i]->spreads, sizeof (boolean));
	bwrite(fd, (genericptr_t) &regions[i]->explosive, sizeof (boolean));
	bwrite(fd, (genericptr_t) &regions[i]->blast_dice, sizeof (int));
	bwrite(fd, (genericptr_t) &regions[i]->blast_adtyp, sizeof (uchar));
    }

skip_lots:
    if (release_data(mode))
	clear_regions();
}

void
rest_regions(fd, ghostly)
int fd;
boolean ghostly; /* If a bones file restore */
{
    int i, j;
    unsigned n;
    long tmstamp;
    char *msg_buf;

    clear_regions();		/* Just for security */
    mread(fd, (genericptr_t) &tmstamp, sizeof (tmstamp));
    if (ghostly || !u.uz.dlevel) tmstamp = 0;
    else tmstamp = (moves - tmstamp);
    elapsed_turns = tmstamp;
    mread(fd, (genericptr_t) &n_regions, sizeof (n_regions));
    max_regions = n_regions;
    if (n_regions > 0)
	regions = (NhRegion **) alloc(sizeof (NhRegion *) * n_regions);
    for (i = 0; i < n_regions; i++) {
	regions[i] = (NhRegion *) alloc(sizeof (NhRegion));
	mread(fd, (genericptr_t) &regions[i]->bounding_box, sizeof (NhRect));
	mread(fd, (genericptr_t) &regions[i]->nrects, sizeof (short));

	if (regions[i]->nrects > 0)
	    regions[i]->rects = (NhRect *)
				  alloc(sizeof (NhRect) * regions[i]->nrects);
	for (j = 0; j < regions[i]->nrects; j++)
	    mread(fd, (genericptr_t) &regions[i]->rects[j], sizeof (NhRect));
	mread(fd, (genericptr_t) &regions[i]->attach_2_u, sizeof (boolean));
	mread(fd, (genericptr_t) &regions[i]->attach_2_m, sizeof (unsigned));
	mread(fd, (genericptr_t) &regions[i]->rx, sizeof (int));
	mread(fd, (genericptr_t) &regions[i]->ry, sizeof (int));

	mread(fd, (genericptr_t) &n, sizeof n);
	if (n > 0) {
	    msg_buf = (char *) alloc(n + 1);
	    mread(fd, (genericptr_t) msg_buf, n);
	    msg_buf[n] = '\0';
	    regions[i]->enter_msg = (const char *) msg_buf;
	} else
	    regions[i]->enter_msg = NULL;

	mread(fd, (genericptr_t) &n, sizeof n);
	if (n > 0) {
	    msg_buf = (char *) alloc(n + 1);
	    mread(fd, (genericptr_t) msg_buf, n);
	    msg_buf[n] = '\0';
	    regions[i]->leave_msg = (const char *) msg_buf;
	} else
	    regions[i]->leave_msg = NULL;

	mread(fd, (genericptr_t) &regions[i]->ttl, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->expire_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->can_enter_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->enter_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->can_leave_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->leave_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->inside_f, sizeof (short));
	mread(fd, (genericptr_t) &regions[i]->player_flags, sizeof (boolean));
	if (ghostly) {	/* settings pertained to old player */
	    clear_hero_inside(regions[i]);
	    clear_heros_fault(regions[i]);
	}
	mread(fd, (genericptr_t) &regions[i]->n_monst, sizeof (short));
	if (regions[i]->n_monst > 0)
	    regions[i]->monsters =
		(unsigned *) alloc(sizeof (unsigned) * regions[i]->n_monst);
	else
	    regions[i]->monsters = NULL;
	regions[i]->max_monst = regions[i]->n_monst;
	for (j = 0; j < regions[i]->n_monst; j++)
	    mread(fd, (genericptr_t) &regions[i]->monsters[j],
		  sizeof (unsigned));
	mread(fd, (genericptr_t) &regions[i]->visible, sizeof (boolean));
	mread(fd, (genericptr_t) &regions[i]->glyph, sizeof (int));
	mread(fd, (genericptr_t) &regions[i]->arg, sizeof (struct region_arg));
	mread(fd, (genericptr_t) &regions[i]->spreads, sizeof (boolean));
	mread(fd, (genericptr_t) &regions[i]->explosive, sizeof (boolean));
	mread(fd, (genericptr_t) &regions[i]->blast_dice, sizeof (int));
	mread(fd, (genericptr_t) &regions[i]->blast_adtyp, sizeof (uchar));
	/* check for expired region; explosive and spreading clouds are left for run_elapsed_clouds_and_traps() */
	if (regions[i]->ttl >= 0 && !regions[i]->explosive && !regions[i]->spreads)
	    regions[i]->ttl =
		(regions[i]->ttl > tmstamp) ? regions[i]->ttl - (short)tmstamp : 0;
    }
    /* remove expired regions, do not trigger the expire_f callback (yet!);
       also update monster lists if this data is coming from a bones file */
    for (i = n_regions - 1; i >= 0; i--)
	if (regions[i]->ttl == 0 && !regions[i]->explosive && !regions[i]->spreads)
	    remove_region(regions[i]);
	else if (ghostly && regions[i]->n_monst > 0)
	    reset_region_mids(regions[i]);
}

/* update monster IDs for region being loaded from bones; `ghostly' implied */
static void
reset_region_mids(reg)
NhRegion *reg;
{
    int i = 0, n = reg->n_monst;
    unsigned *mid_list = reg->monsters;

    while (i < n)
	if (!lookup_id_mapping(mid_list[i], &mid_list[i])) {
	    /* shrink list to remove missing monster; order doesn't matter */
	    mid_list[i] = mid_list[--n];
	} else {
	    /* move on to next monster */
	    ++i;
	}
    reg->n_monst = n;
    return;
}

#if 0
/* not yet used */

/*--------------------------------------------------------------*
 *								*
 *			Create Region with just a message	*
 *								*
 *--------------------------------------------------------------*/

NhRegion *
create_msg_region(x, y, w, h, msg_enter, msg_leave)
xchar x, y;
xchar w, h;
const char *msg_enter;
const char *msg_leave;
{
    NhRect tmprect;
    NhRegion *reg = create_region((NhRect *) 0, 0);

    reg->enter_msg = msg_enter;
    reg->leave_msg = msg_leave;
    tmprect.lx = x;
    tmprect.ly = y;
    tmprect.hx = x + w;
    tmprect.hy = y + h;
    add_rect_to_reg(reg, &tmprect);
    reg->ttl = -1;
    return reg;
}


/*--------------------------------------------------------------*
 *								*
 *			Force Field Related Code		*
 *			(unused yet)				*
 *--------------------------------------------------------------*/

boolean
enter_force_field(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    struct monst *mtmp;

    if (p2 == NULL) {		/* That means the player */
	if (!Blind)
		You("bump into %s. Ouch!",
		    Hallucination ? "an invisible tree" :
			"some kind of invisible wall");
	else
	    pline("Ouch!");
    } else {
	mtmp = (struct monst *) p2;
	if (canseemon(mtmp))
	    pline("%s bumps into %s!", Monnam(mtmp), something);
    }
    return FALSE;
}

NhRegion *
create_force_field(x, y, radius, ttl, yours)
xchar x, y;
int radius, ttl;
boolean yours
{
    int i;
    NhRegion *ff;
    int nrect;
    NhRect tmprect;

    ff = create_region((NhRect *) 0, 0);
    nrect = radius;
    tmprect.lx = x;
    tmprect.hx = x;
    tmprect.ly = y - (radius - 1);
    tmprect.hy = y + (radius - 1);
    for (i = 0; i < nrect; i++) {
	add_rect_to_reg(ff, &tmprect);
	tmprect.lx--;
	tmprect.hx++;
	tmprect.ly++;
	tmprect.hy--;
    }
    ff->ttl = ttl;
    if (yours)
		set_heros_fault(ff);		/* assume player has created it */
	else clear_heros_fault(ff);
 /* ff->can_enter_f = enter_force_field; */
 /* ff->can_leave_f = enter_force_field; */
    add_region(ff);
    return ff;
}

#endif	/*0*/

/*--------------------------------------------------------------*
 *								*
 *			Gas cloud related code			*
 *								*
 *--------------------------------------------------------------*/

boolean
expire_generic_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    int damage;
    struct region_arg *cloud_data;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    
    switch(cloud_data->adtyp){
	case AD_DRST:
		return expire_gas_cloud(p1, p2);
	case AD_SLOW:
		return expire_fog_cloud(p1, p2);
    }

    damage = cloud_data->damage;
    /* If it was a thick cloud, it dissipates a little first */
    if (damage >= 5) {
	damage /= 2;		/* It dissipates, let's do less damage */
	cloud_data->damage = damage;
	reg->ttl = 2;		/* Here's the trick : reset ttl */
	return FALSE;		/* THEN return FALSE, means "still there" */
    }
    return TRUE;		/* OK, it's gone, you can free it! */
}

/* Is x,y in a spreading cloud of the same kind as reg that takes precedence over it, by being stronger or, if equal,
 * earlier? */
static boolean
in_dominant_spreading_cloud(NhRegion *reg, int x, int y)
{
	int i;
	boolean earlier = TRUE;

	for (i = 0; i < n_regions; i++) {
		if (regions[i] == reg) {
			earlier = FALSE;
			continue;
		}
		if (!regions[i]->spreads || regions[i]->explosive || regions[i]->arg.adtyp != reg->arg.adtyp)
			continue;
		if (regions[i]->arg.damage < reg->arg.damage || (regions[i]->arg.damage == reg->arg.damage && !earlier))
			continue;
		if (inside_region(regions[i], x, y))
			return TRUE;
	}
	return FALSE;
}

boolean
inside_generic_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    struct monst *mdef;
    struct region_arg *cloud_data;
    struct attack attk;
    int vis;
    int result;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    mdef = p2 ? (struct monst *) p2: &youmonst;
    /* gas from several vents is no worse than gas from one */
    if (reg->spreads && in_dominant_spreading_cloud(reg, x(mdef), y(mdef)))
	return FALSE;
    switch(cloud_data->adtyp){
	case AD_DRST:
		return inside_gas_cloud(p1, p2);
	case AD_SLOW:
		return inside_fog_cloud(p1, p2);
    }
    /* If not a specially handled type, do generic handling */
    boolean youdef = (mdef == &youmonst);
	int mndx = monsndx(mdef->data);
	if (youdef && Invulnerable)
		return FALSE;
	if(heros_fault(reg) && !youdef) setmangry(mdef);
    attk.aatyp = AT_ENGL;
    attk.adtyp = cloud_data->adtyp;
    attk.damn = cloud_data->damage;
    attk.damd = 1;
    vis = getvis((struct monst *) 0, mdef, 0, 0);
    result = xengulfhurty((struct monst *) 0, mdef, &attk, vis);
	if(!youdef && DEADMONSTER(mdef)) {
		if(heros_fault(reg)){
			/* give experience points */
			if (mvitals[mndx].killed < 255)
				mvitals[mndx].killed++; /*The kills the player specifically has been responsible for*/
			int tmp = experience(mdef, (int)mvitals[mndx].killed);
			more_experienced(tmp, 0);
			newexplevel();		/* will decide if you go up */
		}
	}
    return result & MM_DEF_DIED;
}



/*
 * Here is an example of an expire function that may prolong
 * region life after some mods...
 */
boolean
expire_gas_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    int damage;
    struct region_arg *cloud_data;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    damage = cloud_data->damage;

    /* If it was a thick cloud, it dissipates a little first */
    if (damage >= 5) {
	damage /= 2;		/* It dissipates, let's do less damage */
	cloud_data->damage = damage;
	reg->ttl = 2;		/* Here's the trick : reset ttl */
	return FALSE;		/* THEN return FALSE, means "still there" */
    }
    return TRUE;		/* OK, it's gone, you can free it! */
}
boolean
inside_gas_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    struct monst *mtmp;
    int damage;
    struct region_arg *cloud_data;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    damage = cloud_data->damage;
    if (p2 == NULL) {		/* This means *YOU* Bozo! */
		if (Invulnerable)
			return FALSE;
		if (ublindf && ublindf->otyp == TOWEL){
			if (!rn2(4))
				pline("The %s wards off the noxious fumes!", simple_typename(ublindf->otyp));

			return FALSE;
		}
		if (nonliving(youracedata) || Breathless ||
			youmonst.mtyp == PM_GREEN_DRAGON || (Race_if(PM_HALF_DRAGON) && flags.HDbreath == AD_DRST) ||
			wearing_dragon_armor(&youmonst, PM_GREEN_DRAGON))
			return FALSE;
		if (!Blind)
			make_blinded(1L, FALSE);
		if (!Poison_resistance) {
			pline("%s is burning your %s!", Something, makeplural(body_part(LUNG)));
			if(!Separate_Respiration)
				You("cough and spit %s!", body_part(BLOOD));
			losehp(rnd(damage) + 5, "gas cloud", KILLED_BY_AN);
			return FALSE;
		} else {
			You("cough!");
			return FALSE;
		}
    } else {			/* A monster is inside the cloud */
		mtmp = (struct monst *) p2;

		struct obj *otmp = which_armor(mtmp, W_TOOL);
		if (otmp && otmp->otyp == TOWEL){
			return FALSE;
		}
		/* Non living, non breathing, and
		   poison-resistant monsters are not concerned */
		if (!nonliving(mtmp->data) && !breathless_mon(mtmp) &&
			!resists_poison(mtmp)) {
			if (cansee(mtmp->mx, mtmp->my))
				pline("%s coughs!", Monnam(mtmp));
			if(heros_fault(reg)) setmangry(mtmp);
			if (haseyes(mtmp->data) && mtmp->mcansee) {
				mtmp->mblinded = 1;
				mtmp->mcansee = 0;
			}
			if (resists_poison(mtmp))
				return FALSE;
			mtmp->mhp -= rnd(damage) + 5;
			if (mtmp->mhp <= 0) {
				if (heros_fault(reg))
					killed(mtmp);
				else
					monkilled(mtmp, "gas cloud", AD_DRST);
				if (mtmp->mhp <= 0) {	/* not lifesaved */
					return TRUE;
				}
			}
		}
    }
    return FALSE;		/* Monster is still alive */
}

NhRegion *
create_generic_cloud(x, y, radius, cloud_data, yours)
xchar x, y;
int radius;
struct region_arg *cloud_data;
boolean yours;
{
    NhRegion *cloud;
    int i, nrect;
    NhRect tmprect;

    cloud = create_region((NhRect *) 0, 0);
    nrect = radius;
    tmprect.lx = x;
    tmprect.hx = x;
    tmprect.ly = y - (radius - 1);
    tmprect.hy = y + (radius - 1);
    for (i = 0; i < nrect; i++) {
	add_rect_to_reg(cloud, &tmprect);
	tmprect.lx--;
	tmprect.hx++;
	tmprect.ly++;
	tmprect.hy--;
    }
    cloud->ttl = rn1(3,4);
	cloud->rx = x;
	cloud->ry = y;
	if (yours)
		set_heros_fault(cloud);		/* assume player has created it */
	else clear_heros_fault(cloud);
    cloud->inside_f = INSIDE_GENERIC_CLOUD;
    cloud->expire_f = EXPIRE_GENERIC_CLOUD;
    cloud->arg = *cloud_data;
    cloud->visible = TRUE;
    cloud->glyph = cloud_to_glyph(cloud_data->adtyp);
    add_region(cloud);
    return cloud;

}

NhRegion *
create_gas_cloud(x, y, radius, damage, yours)
xchar x, y;
int radius;
int damage;
boolean yours;
{
    NhRegion *cloud;
    int i, nrect;
    NhRect tmprect;
    struct region_arg cloud_data;
    cloud_data.damage = damage;
    cloud_data.adtyp = AD_DRST;

    cloud = create_region((NhRect *) 0, 0);
    nrect = radius;
    tmprect.lx = x;
    tmprect.hx = x;
    tmprect.ly = y - (radius - 1);
    tmprect.hy = y + (radius - 1);
    for (i = 0; i < nrect; i++) {
	add_rect_to_reg(cloud, &tmprect);
	tmprect.lx--;
	tmprect.hx++;
	tmprect.ly++;
	tmprect.hy--;
    }
    cloud->ttl = rn1(3,4);
	cloud->rx = x;
	cloud->ry = y;
	if (yours)
		set_heros_fault(cloud);		/* assume player has created it */
	else clear_heros_fault(cloud);
    cloud->inside_f = INSIDE_GENERIC_CLOUD;
    cloud->expire_f = EXPIRE_GENERIC_CLOUD;
    cloud->arg = cloud_data;
    cloud->visible = TRUE;
    cloud->glyph = cmap_to_glyph(S_cloud);
    add_region(cloud);
    return cloud;
}

boolean
expire_fog_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    return TRUE;		/* OK, it's gone, you can free it! */
}

boolean
inside_fog_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    return FALSE;		/* Monster is still alive */
}

NhRegion *
create_fog_cloud(x, y, radius, damage, yours)
xchar x, y;
int radius;
int damage;
boolean yours;
{
    NhRegion *cloud;
    int i, nrect;
    NhRect tmprect;
    struct region_arg cloud_data;
    cloud_data.damage = damage;
    cloud_data.adtyp = AD_SLOW;

    cloud = create_region((NhRect *) 0, 0);
    nrect = radius;
    tmprect.lx = x;
    tmprect.hx = x;
    tmprect.ly = y - (radius - 1);
    tmprect.hy = y + (radius - 1);
    for (i = 0; i < nrect; i++) {
	add_rect_to_reg(cloud, &tmprect);
	tmprect.lx--;
	tmprect.hx++;
	tmprect.ly++;
	tmprect.hy--;
    }
    cloud->ttl = damage;
	cloud->rx = x;
	cloud->ry = y;
	if (yours)
		set_heros_fault(cloud);		/* assume player has created it */
	else clear_heros_fault(cloud);
    cloud->inside_f = INSIDE_GENERIC_CLOUD;
    cloud->expire_f = EXPIRE_GENERIC_CLOUD;
    cloud->arg = cloud_data;
    cloud->visible = TRUE;
    cloud->glyph = cmap_to_glyph(S_fog);
    add_region(cloud);
    return cloud;
}

boolean
expire_dust_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    int nx, ny;
    int damage;
    struct region_arg *cloud_data;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    damage = cloud_data->damage;
	
	nx = reg->rx - 1 + rn2(3);
	ny = reg->ry - 1 + rn2(3);
	
	if(!isok(nx, ny) || !ZAP_POS(levl[nx][ny].typ)){
		nx = reg->rx;
		ny = reg->ry;
	}
	
    /* Small storms may grow.  Odd damage == growing, low damage == shrinking */
    if (damage%2) {//Odd
		if(damage < 5) damage += rn2(3);//0, 1, or 2
		else damage += rn2(2);//0 or 1, caps growth
		create_dust_cloud(nx, ny, damage, damage);
    } else {//Even
		if(damage > 2){
			damage -= rn2(2)*2;//0 or 2
			create_dust_cloud(nx, ny, damage, damage);
		}
	}
    return TRUE;		/* OK, it's gone, you can free it! */
}

/* Apply the effects, other than damage, of mon (the hero or a monster) breathing
 * Mithardir dust of strength damage. Return the damage mon should take, with
 * *adtyp set to its damage type, or -1 if mon is unaffected.
 */
int
mithardir_dust_inhale(struct monst *mon, int damage, int *adtyp)
{
	boolean youdef = (mon == &youmonst);
	struct permonst *pd = youdef ? youracedata : mon->data;
	struct obj *otmp;

	*adtyp = AD_PHYS;
	if (youdef && Invulnerable)
		return -1;
	if (pd->mtyp == PM_SENTINEL_OF_MITHARDIR) {
		if (youdef)
			healup(damage, 0, FALSE, FALSE);
		else
			mon->mhp = min(mon->mhp+damage, mon->mhpmax);
	}
	if (youdef ? (nonliving(youracedata) || Breathless) : (nonliving(mon->data) || breathless_mon(mon)))
		return -1;
	otmp = youdef ? uarmh : which_armor(mon, W_ARMH);
	if (otmp && otmp->otyp == SHEMAGH) {
		if (youdef && !rn2(4))
			pline("The %s protects you from the dust!", simple_typename(otmp->otyp));
		return -1;
	}
	otmp = youdef ? ublindf : which_armor(mon, W_TOOL);
	if (otmp && otmp->otyp == TOWEL) {
		if (youdef && !rn2(4))
			pline("The %s protects you from the dust!", simple_typename(otmp->otyp));
		return -1;
	}

	if (youdef) {
		if (!Blind)
			make_blinded(1L, FALSE);
		if (damage > 3 && !rn2(20) && !Sick_resistance) {
			//Dormant spores
			make_sick(Sick ? Sick/2L + 1L : ACURR(A_CON)*300L, //~3000 turns
				"white spores", TRUE, SICK_NONVOMITABLE);
			You("are covered with dust and can barely breathe!");
			return rnd(damage);
		} else if (!rn2(10) && !is_anhydrous(youracedata)) {
			//Salt
			You("are covered with dust and can barely breathe!");
			pline("Salt dust burns your %s!", makeplural(body_part(LUNG)));
			if (!Separate_Respiration)
				You("cough and spit %s!", body_part(BLOOD));
			return rnd(damage)+5;
		}
		You("are covered with dust and can barely breathe!");
		return rnd(damage);
	}

	if (haseyes(mon->data) && mon->mcansee) {
		mon->mblinded = 1;
		mon->mcansee = 0;
	}
	if (damage > 3 && !rn2(20) && !resists_sickness(mon)) {
		//Dormant spores: monsters can't be made ill, so they take extra damage instead
		if (cansee(mon->mx, mon->my))
			pline("%s looks sick!", Monnam(mon));
		*adtyp = AD_DRST;
		return rnd(damage)+5+mon->m_lev;
	} else if (!rn2(10) && !is_anhydrous(mon->data)) {
		//Salt
		if (cansee(mon->mx, mon->my))
			pline("%s coughs!", Monnam(mon));
		return rnd(damage)+5;
	}
	if (cansee(mon->mx, mon->my))
		pline("%s struggles to breathe!", Monnam(mon));
	return rnd(damage);
}

boolean
inside_dust_cloud(p1, p2)
genericptr_t p1;
genericptr_t p2;
{
    NhRegion *reg;
    struct monst *mtmp;
    int damage;
    int dmg;
    int adtyp;
    struct region_arg *cloud_data;

    reg = (NhRegion *) p1;
    cloud_data = (struct region_arg *) &reg->arg;
    damage = cloud_data->damage;
    if (p2 == NULL) {		/* This means *YOU* Bozo! */
		dmg = mithardir_dust_inhale(&youmonst, damage, &adtyp);
		if (dmg >= 0) {
			losehp(dmg, "dust storm", KILLED_BY_AN);
			nomul(0, NULL);
		}
		return FALSE;
    } else {			/* A monster is inside the cloud */
		mtmp = (struct monst *) p2;

		dmg = mithardir_dust_inhale(mtmp, damage, &adtyp);
		if (dmg >= 0) {
			if(heros_fault(reg)) setmangry(mtmp);
			mtmp->mhp -= dmg;
			if (mtmp->mhp <= 0) {
				if (heros_fault(reg))
					killed(mtmp);
				else
					monkilled(mtmp, "dust cloud", adtyp);
				if (mtmp->mhp <= 0) {	/* not lifesaved */
					return TRUE;
				}
			}
		}
    }
    return FALSE;		/* Monster is still alive */
}

NhRegion *
create_dust_cloud(x, y, radius, damage)
xchar x, y;
int radius;
int damage;
{
    NhRegion *cloud;
    int i, nrect;
    NhRect tmprect;
    struct region_arg cloud_data;
    cloud_data.damage = damage;
    cloud_data.adtyp = AD_PHYS;

    cloud = create_region((NhRect *) 0, 0);
    nrect = radius;
    tmprect.lx = x;
    tmprect.hx = x;
    tmprect.ly = y - (radius - 1);
    tmprect.hy = y + (radius - 1);
    for (i = 0; i < nrect; i++) {
	add_rect_to_reg(cloud, &tmprect);
	tmprect.lx--;
	tmprect.hx++;
	tmprect.ly++;
	tmprect.hy--;
    }
    cloud->ttl = rnd(3)+rnd(3)+rnd(3);//3 - 9, normalish distribution
	cloud->rx = x;
	cloud->ry = y;
	clear_heros_fault(cloud);/* assumes never the player's fault */
    cloud->inside_f = INSIDE_DUST_CLOUD;
    cloud->expire_f = EXPIRE_DUST_CLOUD;
    cloud->arg = cloud_data;
    cloud->visible = TRUE;
    cloud->glyph = cmap_to_glyph(S_dust);
    add_region(cloud);
    return cloud;
}

/* Releases a cloud of damage type adtyp at x,y that spreads for the given number of turns and then vanishes. */
NhRegion *
create_spreading_cloud(int x, int y, int adtyp, int damage, int turns, boolean yours)
{
	NhRegion *cloud;
	struct region_arg cloud_data;

	if (adtyp == AD_DRST)
		cloud = create_gas_cloud(x, y, 1, damage, yours);
	else {
		cloud_data.adtyp = adtyp;
		cloud_data.damage = damage;
		cloud = create_generic_cloud(x, y, 1, &cloud_data, yours);
	}
	cloud->ttl = turns;
	cloud->spreads = TRUE;
	cloud->expire_f = NO_CALLBACK;	/* otherwise, strong gas would linger */
	return cloud;
}

/* Releases gas at x,y that spreads for fuse turns and then explodes for dice d6 of fire damage. */
NhRegion *
create_explosive_cloud(int x, int y, int dice, int fuse, boolean yours)
{
	NhRegion *cloud;
	NhRect rect;

	rect.lx = rect.hx = x;
	rect.ly = rect.hy = y;
	cloud = create_region(&rect, 1);
	cloud->ttl = fuse + 1;
	cloud->rx = x;
	cloud->ry = y;
	if (yours)
		set_heros_fault(cloud);
	else
		clear_heros_fault(cloud);
	cloud->spreads = TRUE;
	cloud->explosive = TRUE;
	cloud->blast_dice = dice;
	cloud->blast_adtyp = AD_FIRE;
	cloud->visible = TRUE;
	cloud->glyph = cmap_to_glyph(S_volatile_gas);
	add_region(cloud);
	if (hero_inside(cloud))
		gas_envelops_hero(cloud);
	return cloud;
}

/*region.c*/
