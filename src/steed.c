/*	SCCS Id: @(#)steed.c	3.4	2003/01/10	*/
/* Copyright (c) Kevin Hugo, 1998-1999. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"



#ifdef STEED

/* Monsters that might be ridden */
static NEARDATA const char steeds[] = {
	S_QUADRUPED, S_UNICORN, S_LAW_ANGEL, S_NEU_ANGEL, S_CHA_ANGEL, S_CENTAUR, S_DRAGON, S_JABBERWOCK, '\0'
};

static NEARDATA const char drow_steeds[] = {
	S_SPIDER, S_LIZARD, S_DEMON, '\0'
};

static NEARDATA const char orc_steeds[] = {
	S_DOG, S_DEMON, '\0'
};

static NEARDATA const char valk_steeds[] = {
	S_DOG,  '\0'
};

STATIC_DCL boolean FDECL(landing_spot, (coord *, int, int));

/* caller has decided that hero can't reach something while mounted */
void
rider_cant_reach()
{
     You("aren't skilled enough to reach from %s.", y_monnam(u.usteed));
}

/*** Putting the saddle on ***/

/* Can this monster wear a saddle? */
boolean
can_saddle(mtmp, otmp)
	struct monst *mtmp;
	struct obj *otmp;
{
	struct permonst *ptr = mtmp->data;

	return ((index(steeds, ptr->mlet) ||
				(Race_if(PM_ORC) && index(orc_steeds, ptr->mlet)) ||
				(Role_if(PM_VALKYRIE) && index(valk_steeds, ptr->mlet)) ||
				((RACE_IF_DROW_MYRKALFR) && index(drow_steeds, ptr->mlet)) ||
				(Race_if(PM_VAMPIRE) && is_vampire(ptr)) ||
				(ptr->mtyp == PM_BYAKHEE) ||
				(ptr->mtyp == PM_GOLDEN_DISK)
			) && 
			(ptr->msize >= MZ_MEDIUM) &&
			!(humanoid(ptr) && ptr->mtyp != PM_SPROW) &&
			!amorphous_mon(mtmp) && !is_gaseous_noequip(ptr) && 
			((otmp && check_oprop(otmp, OPROP_PHSEW)) || !(noncorporeal(ptr) || unsolid(ptr)))
			);
}

boolean
generic_saddle(struct permonst *ptr)
{
	return ((index(steeds, ptr->mlet) ||
				(ptr->mtyp == PM_BYAKHEE)
			) && 
			(ptr->msize >= MZ_MEDIUM) &&
			!(humanoid(ptr) && ptr->mtyp != PM_SPROW) &&
			!amorphous(ptr) && !is_gaseous_noequip(ptr)
	);
}

int
use_saddle(otmp)
	struct obj *otmp;
{
	struct monst *mtmp;
	struct permonst *ptr;
	int chance;
	const char *s;


	/* Can you use it? */
	if (nolimbs(youracedata)) {
		You("have no limbs!");	/* not `body_part(HAND)' */
		return 0;
	} else if (nohands(youracedata)) {
		You("have no hands!");	/* not `body_part(HAND)' */
		return 0;
	} else if (!freehand()) {
		You("have no free %s.", body_part(HAND));
		return 0;
	}

	/* Select an animal */
	if (u.uswallow || Underwater || !getdir((char *)0)) {
	    pline1(Never_mind);
	    return 0;
	}
	if (!u.dx && !u.dy) {
	    if (generic_saddle(youracedata)) {
		if (usaddle) {
		    You("are already wearing a saddle.");
		    return 1;
		}
		if (otmp->oartifact && !touch_artifact(otmp, &youmonst, FALSE))
		    return 1;
		if (otmp->owornmask) remove_worn_item(otmp, FALSE);
		setworn(otmp, W_SADDLE);
		Saddle_on();
		You("put on the saddle.");
		return 1;
	    }
	    pline("Saddle yourself?  Very funny...");
	    return 0;
	}
	if (!isok(u.ux+u.dx, u.uy+u.dy) ||
			!(mtmp = m_at(u.ux+u.dx, u.uy+u.dy)) ||
			!canspotmon(mtmp)) {
	    pline("I see nobody there.");
	    return 1;
	}

	/* Is this a valid monster? */
	if (mtmp->misc_worn_check & W_SADDLE ||
			which_armor(mtmp, W_SADDLE)) {
	    pline("%s doesn't need another one.", Monnam(mtmp));
	    return 1;
	}
	ptr = mtmp->data;
	if (touch_petrifies(ptr) && !uarmg && !Stone_resistance) {
	    char kbuf[BUFSZ];

	    You("touch %s.", mon_nam(mtmp));
 	    if (!(poly_when_stoned(youracedata) && polymon(PM_STONE_GOLEM))) {
		Sprintf(kbuf, "attempting to saddle %s", an(mtmp->data->mname));
		instapetrify(kbuf);
 	    }
	}
	if (ptr->mtyp == PM_INCUBUS || ptr->mtyp == PM_SUCCUBUS) {
	    pline("Shame on you!");
	    exercise(A_WIS, FALSE);
	    return 1;
	}
	if (mtmp->isshk || mtmp->ispriest ||
			mtmp->isgd || mtmp->iswiz) {
	    pline("I think %s would mind.", mon_nam(mtmp));
	    return 1;
	}
	if (!can_saddle(mtmp, otmp)) {
		You_cant("saddle such a creature.");
		return 1;
	}

	/* Calculate your chance */
	chance = ACURR(A_DEX) + ACURR(A_CHA)/2 + 2*mtmp->mtame;
	chance += u.ulevel * (mtmp->mtame ? 20 : 5);
	if (!mtmp->mtame) chance -= 10*mtmp->m_lev;
	if (Role_if(PM_KNIGHT))
	    chance += 20;
	switch (P_SKILL(P_RIDING)) {
	case P_ISRESTRICTED:
	case P_UNSKILLED:
	default:
	    chance -= 20;	break;
	case P_BASIC:
	    break;
	case P_SKILLED:
	    chance += 15;	break;
	case P_EXPERT:
	    chance += 30;	break;
	}
	if (Confusion || Fumbling || Glib)
	    chance -= 20;
	else{
		if (uarmg && uarmg->otyp == find_rgloves())
			/* Bonus for wearing "riding" (but not fumbling) gloves */
			chance += 10;
		if (uarmf && uarmf->otyp == find_rboots())
			/* ... and for "riding boots" */
			chance += 10;
	}
	if (otmp->cursed)
	    chance -= 50;

	/* Make the attempt */
	if (rn2(100) < chance) {
	    You("put the saddle on %s.", mon_nam(mtmp));
	    if (otmp->owornmask) remove_worn_item(otmp, FALSE);
	    freeinv(otmp);
	    /* mpickobj may free otmp it if merges, but we have already
	       checked for a saddle above, so no merger should happen */
	    (void) mpickobj(mtmp, otmp);
	    mtmp->misc_worn_check |= W_SADDLE;
	    otmp->owornmask = W_SADDLE;
	    otmp->leashmon = mtmp->m_id;
	    update_mon_intrinsics(mtmp, otmp, TRUE, FALSE);
	} else
	    pline("%s resists!", Monnam(mtmp));
	return 1;
}


/*** Riding the monster ***/

/* Can we ride this monster?  Caller should also check can_saddle() */
boolean
can_ride(mtmp)
	struct monst *mtmp;
{
	return (mtmp->mtame && humanoid(youracedata) &&
			(mtmp->mtyp == PM_GOLDEN_DISK ? youracedata->msize <= mtmp->data->msize :
				(!verysmall(youracedata) && !bigmonst(youracedata))) &&
			(!Underwater || mon_resistance(mtmp,SWIMMING)));
}


int
doride()
{
	boolean forcemount = FALSE;

	if (u.usteed)
	    dismount_steed(DISMOUNT_BYCHOICE);
	else if (u.urider)
	    rider_dismounts_you(DISMOUNT_BYCHOICE);
	
	else if (getdir((char *)0) && isok(u.ux+u.dx, u.uy+u.dy)) {
#ifdef WIZARD
	if (wizard && yn("Force the mount to succeed?") == 'y')
		forcemount = TRUE;
#endif
	    return (mount_steed(m_at(u.ux+u.dx, u.uy+u.dy), forcemount)) ? MOVE_STANDARD : MOVE_CANCELLED;
	} else
	    return MOVE_CANCELLED;
	return MOVE_STANDARD;
}

boolean
rider_mounts_you(struct monst *mtmp)
{
	if(u.uswallow || u.ustuck){
		You("are stuck here for now.");
		return FALSE;
	}
	if (youmonst.mprone) {
	    You_cant("be ridden while lying down.");
	    return FALSE;
	}

	if(!mtmp){
		pline("You're already being ridden by a patch of empty %s.", Underwater ? "water" : "air");
		return FALSE;
	}
	if(mtmp->mprone){
		pline("%s is lying down and can't mount you.", Monnam(mtmp));
		return FALSE;
	}
	if(!humanoid(mtmp->data) || verysmall(mtmp->data) || mtmp->data->msize > youracedata->msize || slithy(mtmp->data)){
		pline("%s won't fit on a saddle.", Monnam(mtmp));
		return FALSE;
	}
	if(!usaddle){
		You("are not saddled.");
		return FALSE;
	}
	if(!is_silent(youracedata)){
		You("direct %s to hop on your back.", mon_nam(mtmp));
	}
	else {
		You("indicate to %s to hop on your back.", mon_nam(mtmp));
	}
	if(touch_petrifies(mtmp->data) && !Stone_resistance){
		char kbuf[BUFSZ];
		
		You("touch %s.", mon_nam(mtmp));
		Sprintf(kbuf, "attempting to have %s ride you", an(mtmp->data->mname));
		instapetrify(kbuf);
		return FALSE;
	}
	if(!mtmp->mpeaceful){
		pline("%s continues trying to kill you.", Monnam(mtmp));
		return FALSE;
	}
	if(!mtmp->mtame){
		pline("%s ignores you.", Monnam(mtmp));
		return FALSE;
	}
	if(mtmp->mtrapped){
	    struct trap *t = t_at(mtmp->mx, mtmp->my);
		
	    You_cant("have %s ride you while %s's trapped in %s.",
		     mon_nam(mtmp), mhe(mtmp),
		    t ? an(defsyms[trap_to_defsym(t->ttyp)].explanation) : "something");
	    return (FALSE);
	}
	if(Underwater && amphibious_mon(mtmp)){
		You_cant("have %s ride you while underwater.", mon_nam(mtmp));
		return FALSE;
	}
	pline("%s mounts.", Monnam(mtmp));
	u.urider = mtmp;
	if(mon_resistance(mtmp, FLYING)) {
		boolean was_flying = Flying;
		EFlying |= W_RIDER;
		if(!was_flying && Flying) {
			float_up();
			spoteffects(FALSE);
		}
	}
	int x = mtmp->mx;
	int y = mtmp->my;
	remove_monster(x, y);
	newsym(x, y);
	mtmp->mx = u.ux;
	mtmp->my = u.uy;
	return TRUE;
}


/* Start riding, with the given monster */
boolean
mount_steed(mtmp, force)
	struct monst *mtmp;	/* The animal */
	boolean force;		/* Quietly force this animal */
{
	struct obj *otmp;
	char buf[BUFSZ];
	struct permonst *ptr;
	int chance=0;
	const char *s;

	/* Sanity checks */
	if (u.usteed) {
	    You("are already riding %s.", mon_nam(u.usteed));
	    return (FALSE);
	}

	if (u.urider) {
	    You("are already being ridden by %s.", mon_nam(u.urider));
	    return (FALSE);
	}

	if (generic_saddle(youracedata) && usaddle) {
		return rider_mounts_you(mtmp);
	}

	if (youmonst.mprone) {
	    You_cant("mount up while lying down.");
	    return (FALSE);
	}

	/* Is the player in the right form? */
	if (Hallucination && !force) {
	    pline("Maybe you should find a designated driver.");
	    return (FALSE);
	}
	/* While riding Wounded_legs refers to the steed's,
	 * not the hero's legs.
	 * That opens up a potential abuse where the player
	 * can mount a steed, then dismount immediately to
	 * heal leg damage, because leg damage is always
	 * healed upon dismount (Wounded_legs context switch).
	 * By preventing a hero with Wounded_legs from
	 * mounting a steed, the potential for abuse is
	 * minimized, if not eliminated altogether.
	 */
	if (Wounded_legs) {
	    Your("%s are in no shape for riding.", makeplural(body_part(LEG)));
#ifdef WIZARD
	    if (force && wizard && yn("Heal your legs?") == 'y')
		HWounded_legs = EWounded_legs = 0;
	    else
#endif
	    return (FALSE);
	}

	if (!mtmp) {
	    pline("I see nobody there.");
	    return (FALSE);
	}

	if (mtmp->mprone) {
	    pline("%s is lying down and can't be mounted.", Monnam(mtmp));
	    return (FALSE);
	}

	if (Upolyd && (!humanoid(youracedata) || (verysmall(youracedata) && needs_saddle(mtmp->data)) ||
			youracedata->msize > mtmp->data->msize || slithy(youracedata))) {
	    if (needs_saddle(mtmp->data))
		You("won't fit on a saddle.");
	    else
		You("won't fit on %s.", mon_nam(mtmp));
	    return (FALSE);
	}
	if(!force && (near_capacity() > SLT_ENCUMBER)) {
	    You_cant("do that while carrying so much stuff.");
	    return (FALSE);
	}

	/* Can the player reach and see the monster? */
	if (!force && ((Blind && !Blind_telepat) ||
		mtmp->mundetected ||
		mtmp->m_ap_type == M_AP_FURNITURE ||
		mtmp->m_ap_type == M_AP_OBJECT)) {
	    pline("I see nobody there.");
	    return (FALSE);
	}
	if (u.uswallow || u.ustuck || u.utrap || Punished ||
	    !test_move(u.ux, u.uy, mtmp->mx-u.ux, mtmp->my-u.uy, TEST_MOVE)) {
	    if (Punished || !(u.uswallow || u.ustuck || u.utrap))
		You("are unable to swing your %s over.", body_part(LEG)); 
	    else
		You("are stuck here for now.");
	    return (FALSE);
	}

	/* Is this a valid monster? */
	otmp = which_armor(mtmp, W_SADDLE);
	if (!otmp && needs_saddle(mtmp->data)) {
	    pline("%s is not saddled.", Monnam(mtmp));
	    return (FALSE);
	}
	ptr = mtmp->data;
	if (touch_petrifies(ptr) && !Stone_resistance) {
	    char kbuf[BUFSZ];

	    You("touch %s.", mon_nam(mtmp));
	    Sprintf(kbuf, "attempting to ride %s", an(mtmp->data->mname));
	    instapetrify(kbuf);
	}
	if (!mtmp->mtame) {
	    pline("I think %s would mind.", mon_nam(mtmp));
	    return (FALSE);
	}
	if (mtmp->mtrapped) {
	    struct trap *t = t_at(mtmp->mx, mtmp->my);
		
	    You_cant("mount %s while %s's trapped in %s.",
		     mon_nam(mtmp), mhe(mtmp),
		    t ? an(defsyms[trap_to_defsym(t->ttyp)].explanation) : "something");
	    return (FALSE);
	}
	
	if (!force && !(Role_if(PM_KNIGHT) || Role_if(PM_NOBLEMAN)) 
		&& !(get_mx(mtmp, MX_EDOG) && (EDOG(mtmp)->loyal || EDOG(mtmp)->dominated))
		&& !(mtmp->mtame && is_vampire(mtmp->data) && check_vampire(VAMPIRE_THRALLS))
		&& !(--mtmp->mtame)
	) {
	    /* no longer tame */
	    newsym(mtmp->mx, mtmp->my);
	    pline("%s resists%s!", Monnam(mtmp),
		  mtmp->mleashed ? " and its leash comes off" : "");
	    if (mtmp->mleashed) m_unleash(mtmp, FALSE);
	    return (FALSE);
	}
	if (!force && Underwater && !mon_resistance(mtmp,SWIMMING)) {
	    You_cant("ride that creature while under water.");
	    return (FALSE);
	}
	if (!can_saddle(mtmp, otmp) || !can_ride(mtmp)) {
	    You_cant("ride such a creature.");
	    return (0);
	}

	/* Is the player impaired? */
	if (!force && !mon_resistance(mtmp,LEVITATION) && !mon_resistance(mtmp,FLYING) &&
			Levitation && !Lev_at_will) {
	    You("cannot reach %s.", mon_nam(mtmp));
	    return (FALSE);
	}
	if (!force && uarm && is_metallic(uarm) &&
			greatest_erosion(uarm)) {
	    Your("%s armor is too stiff to be able to mount %s.",
			uarm->oeroded ? "rusty" : "corroded",
			mon_nam(mtmp));
	    return (FALSE);
	}
	
	//So, you can at least ATTEMPT to mount. Now calculate chances!
	chance = u.ulevel+mtmp->mtame;
	if(Confusion) chance -= 30;
	if(Glib) chance -= 30;
	if(Fumbling) chance -= 20;
	if(Wounded_legs) chance -= 20;
	if (uarmg &&
		(s = OBJ_DESCR(objects[uarmg->otyp])) != (char *)0 &&
		!strncmp(s, "riding ", 7))
		/* Bonus for wearing "riding" (but not fumbling) gloves */
		chance += 10;
	if (uarmf &&
		(s = OBJ_DESCR(objects[uarmf->otyp])) != (char *)0 &&
		!strncmp(s, "riding ", 7))
		/* ... and for "riding boots" */
		chance += 10;
	if (!force && ((otmp && otmp->cursed) || chance < rnd(MAXULEV/2+5))) {
	    if (Levitation) {
			pline("%s slips away from you.", Monnam(mtmp));
			return FALSE;
	    }
	    You("slip while trying to get on %s.", mon_nam(mtmp));

	    Sprintf(buf, "slipped while mounting %s",
		    /* "a saddled mumak" or "a saddled pony called Dobbin" */
		    x_monnam(mtmp, ARTICLE_A, (char *)0,
			SUPPRESS_IT|SUPPRESS_INVISIBLE|SUPPRESS_HALLUCINATION,
			     TRUE));
	    losehp(rn1(5,10), buf, NO_KILLER_PREFIX);
	    return (FALSE);
	}

	/* Success */
	if (!force) {
	    if (Levitation && !mon_resistance(mtmp,LEVITATION) && !mon_resistance(mtmp,FLYING))
	    	/* Must have Lev_at_will at this point */
	    	pline("%s magically floats up!", Monnam(mtmp));
	    You("mount %s.", mon_nam(mtmp));
	}
	/* setuwep handles polearms differently when you're mounted */
	if (uwep && is_pole(uwep)) unweapon = FALSE;
	u.usteed = mtmp;
	remove_monster(mtmp->mx, mtmp->my);
	teleds(mtmp->mx, mtmp->my, TRUE);
	return (TRUE);
}


/* You and your steed have moved */
void
exercise_steed()
{
	if (!u.usteed && !u.urider)
		return;

	/* It takes many turns of riding to exercise skill */
	if (u.urideturns++ >= 79) {
	    u.urideturns = 0;
	    use_skill(P_RIDING, 1);
	}
	return;
}


/* The player kicks or whips the steed */
void
kick_steed()
{
	char He[4];
	if (!u.usteed)
	    return;

	/* [ALI] Various effects of kicking sleeping/paralyzed steeds */
	if (u.usteed->msleeping || !u.usteed->mcanmove) {
	    /* We assume a message has just been output of the form
	     * "You kick <steed>."
	     */
	    Strcpy(He, mhe(u.usteed));
	    *He = highc(*He);
	    if ((u.usteed->mcanmove || u.usteed->mfrozen) && !rn2(2)) {
		if (u.usteed->mcanmove)
		    u.usteed->msleeping = 0;
		else if (u.usteed->mfrozen > 2)
		    u.usteed->mfrozen -= 2;
		else {
		    u.usteed->mfrozen = 0;
		    u.usteed->mcanmove = 1;
		}
		if (u.usteed->msleeping || !u.usteed->mcanmove)
		    pline("%s stirs.", He);
		else
		    pline("%s rouses %sself!", He, mhim(u.usteed));
	    } else
		pline("%s does not respond.", He);
	    return;
	}

	/* Make the steed less tame and check if it resists */
	if(!(get_mx(u.usteed, MX_EDOG) && (EDOG(u.usteed)->loyal || EDOG(u.usteed)->dominated))
		&& !(u.usteed->mtame && is_vampire(u.usteed->data) && check_vampire(VAMPIRE_THRALLS))
	){
		if (u.usteed->mtame) u.usteed->mtame--;
		if (!u.usteed->mtame && u.usteed->mleashed) m_unleash(u.usteed, TRUE);
		if (!u.usteed->mtame || (u.ulevel+u.usteed->mtame+P_SKILL(P_RIDING) < rnd(MAXULEV/2+5))) {
			if (!u.usteed->mtame) untame(u.usteed, 0);
			else dismount_steed(DISMOUNT_THROWN);
			return;
		}
	}

	pline("%s gallops!", Monnam(u.usteed));
	u.ugallop += rn1(20, 30);
	return;
}

/*
 * Try to find a dismount point adjacent to the steed's location.
 * If all else fails, try enexto().  Use enexto() as a last resort because
 * enexto() chooses its point randomly, possibly even outside the
 * room's walls, which is not what we want.
 * Adapted from mail daemon code.
 */
STATIC_OVL boolean
landing_spot(spot, reason, forceit)
coord *spot;	/* landing position (we fill it in) */
int reason;
int forceit;
{
    int i = 0, x, y, distance, min_distance = -1;
    boolean found = FALSE;
    struct trap *t;

    /* avoid known traps (i == 0) and boulders, but allow them as a backup */
    if (reason != DISMOUNT_BYCHOICE || Stunned || Confusion || Fumbling) i = 1;
    for (; !found && i < 2; ++i) {
	for (x = u.ux-1; x <= u.ux+1; x++)
	    for (y = u.uy-1; y <= u.uy+1; y++) {
		if (!isok(x, y) || (x == u.ux && y == u.uy)) continue;

		if (ACCESSIBLE(levl[x][y].typ) &&
			    !MON_AT(x,y) && !closed_door(x,y)) {
		    distance = distu(x,y);
		    if (min_distance < 0 || distance < min_distance ||
			    (distance == min_distance && rn2(2))) {
			if (i > 0 || (((t = t_at(x, y)) == 0 || !t->tseen) &&
				      (!boulder_at(x, y) ||
				       throws_rocks(youracedata) || (u.sealsActive&SEAL_YMIR)))) {
			    spot->x = x;
			    spot->y = y;
			    min_distance = distance;
			    found = TRUE;
			}
		    }
		}
	    }
    }

    /* If we didn't find a good spot and forceit is on, try enexto(). */
    if (forceit && min_distance < 0 &&
		!enexto(spot, u.ux, u.uy, youracedata))
	return FALSE;

    return found;
}

/* Stop riding the current steed */
void
dismount_steed(reason)
	int reason;		/* Player was thrown off etc. */
{
	struct monst *mtmp;
	struct obj *otmp;
	coord cc;
	const char *verb = "fall";
	boolean repair_leg_damage = TRUE;
	unsigned save_utrap = u.utrap;
	boolean have_spot = landing_spot(&cc,reason,0);
	
	mtmp = u.usteed;		/* make a copy of steed pointer */
	/* Sanity check */
	if (!mtmp)		/* Just return silently */
	    return;

	/* Check the reason for dismounting */
	otmp = which_armor(mtmp, W_SADDLE);
	switch (reason) {
	    case DISMOUNT_THROWN:
		verb = "are thrown";
	    case DISMOUNT_FELL:
		You("%s off of %s!", verb, mon_nam(mtmp));
	    case DISMOUNT_VANISHED:
		if (!have_spot) have_spot = landing_spot(&cc,reason,1);
		losehp(rn1(10,10), "riding accident", KILLED_BY_AN);
		set_wounded_legs(BOTH_SIDES, (int)HWounded_legs + rn1(5,5));
		repair_leg_damage = FALSE;
		break;
	    case DISMOUNT_POLY:
		You("can no longer ride %s.", mon_nam(u.usteed));
		if (!have_spot) have_spot = landing_spot(&cc,reason,1);
		break;
	    case DISMOUNT_ENGULFED:
		/* caller displays message */
		break;
	    case DISMOUNT_BONES:
		/* hero has just died... */
		break;
	    case DISMOUNT_GENERIC:
		/* no messages, just make it so */
		break;
	    case DISMOUNT_BYCHOICE:
	    default:
		if (otmp && otmp->cursed && !Weldproof) {
		    You("can't.  The saddle %s cursed.",
			otmp->bknown ? "is" : "seems to be");
		    otmp->bknown = TRUE;
		    return;
		}
		if (!have_spot) {
		    You("can't. There isn't anywhere for you to stand.");
		    return;
		}
		if (!M_HAS_NAME(mtmp)) {
			pline("You've been through the dungeon on %s with no name.",
				an(mtmp->data->mname));
			if (Hallucination)
				pline("It felt good to get out of the rain.");
		} else
			You("dismount %s.", mon_nam(mtmp));
	}
	/* While riding these refer to the steed's legs
	 * so after dismounting they refer to the player's
	 * legs once again.
	 */
	if (repair_leg_damage) HWounded_legs = EWounded_legs = 0;

	/* Release the steed and saddle */
	u.usteed = 0;
	u.ugallop = 0L;

	/* Set player and steed's position.  Try moving the player first
	   unless we're in the midst of creating a bones file. */
	if (reason == DISMOUNT_BONES) {
	    /* move the steed to an adjacent square */
	    if (enexto_mon(&cc, u.ux, u.uy, mtmp))
		rloc_to(mtmp, cc.x, cc.y);
	    else	/* evidently no room nearby; move steed elsewhere */
		(void) rloc(mtmp, FALSE);
	    return;
	}
	if (!DEADMONSTER(mtmp)) {
	    place_monster(mtmp, u.ux, u.uy);
	    if (!u.uswallow && !u.ustuck && have_spot) {
		struct permonst *mdat = mtmp->data;

		/* The steed may drop into water/lava */
		if (!mon_resistance(mtmp,FLYING) && !mon_resistance(mtmp,LEVITATION) && !is_clinger(mdat)) {
		    if (is_pool(u.ux, u.uy, FALSE)) {
			if (!Underwater)
			    pline("%s falls into the %s!", Monnam(mtmp),
							surface(u.ux, u.uy));
			if (!mon_resistance(mtmp,SWIMMING) && !amphibious_mon(mtmp)) {
			    killed(mtmp);
			    adjalign(-1);
			}
		    } else if (is_lava(u.ux, u.uy)) {
			pline("%s is pulled into the lava!", Monnam(mtmp));
			if (!likes_lava(mdat)) {
			    killed(mtmp);
			    adjalign(-1);
			}
		    }
		}
	    /* Steed dismounting consists of two steps: being moved to another
	     * square, and descending to the floor.  We have functions to do
	     * each of these activities, but they're normally called
	     * individually and include an attempt to look at or pick up the
	     * objects on the floor:
	     * teleds() --> spoteffects() --> pickup()
	     * float_down() --> pickup()
	     * We use this kludge to make sure there is only one such attempt.
	     *
	     * Clearly this is not the best way to do it.  A full fix would
	     * involve having these functions not call pickup() at all, instead
	     * calling them first and calling pickup() afterwards.  But it
	     * would take a lot of work to keep this change from having any
	     * unforseen side effects (for instance, you would no longer be
	     * able to walk onto a square with a hole, and autopickup before
	     * falling into the hole).
	     */
		/* [ALI] No need to move the player if the steed died. */
		if (!DEADMONSTER(mtmp)) {
		    /* Keep steed here, move the player to cc;
		     * teleds() clears u.utrap
		     */
		    in_steed_dismounting = TRUE;
		    teleds(cc.x, cc.y, TRUE);
		    in_steed_dismounting = FALSE;

		    /* Put your steed in your trap */
		    if (save_utrap)
			(void) mintrap(mtmp);
		}
	    /* Couldn't... try placing the steed */
	    } else if (enexto_mon(&cc, u.ux, u.uy, mtmp)) {
		/* Keep player here, move the steed to cc */
		rloc_to(mtmp, cc.x, cc.y);
		/* Player stays put */
	    /* Otherwise, kill the steed */
	    } else {
		killed(mtmp);
		adjalign(-1);
	    }
	}

	/* Return the player to the floor */
	if (reason != DISMOUNT_ENGULFED) {
	    in_steed_dismounting = TRUE;
	    (void) float_down(0L, W_SADDLE);
	    in_steed_dismounting = FALSE;
	    flags.botl = 1;
	    (void)encumber_msg();
	    vision_full_recalc = 1;
	} else
	    flags.botl = 1;
	/* polearms behave differently when not mounted */
	if (uwep && is_pole(uwep)) unweapon = TRUE;
	return;
}

void
rider_dismounts_you(int reason)
{
	struct monst *mtmp = u.urider;
	coord cc;
	const char *verb = "falls";

	mtmp = u.urider;		/* make a copy of rider pointer */
	/* Sanity check */
	if (!mtmp)		/* Just return silently */
	    return;

	boolean have_spot = enexto_mon(&cc, u.ux, u.uy, mtmp);

	/* Check the reason for dismounting */
	switch(reason){
		case DISMOUNT_THROWN:
			verb = "is thrown";
			/* fall through */
		case DISMOUNT_FELL:
			pline("%s %s off of your back!", Monnam(mtmp), verb);
			break;
		case DISMOUNT_VANISHED:
			break;
		case DISMOUNT_POLY:
			You("can no longer be ridden by %s.", mon_nam(u.urider));
			break;
		case DISMOUNT_ENGULFED:
			/* caller displays message */
			break;
		case DISMOUNT_BONES:
			/* hero has just died... */
			break;
		case DISMOUNT_GENERIC:
			/* no messages, just make it so */
			break;
		case DISMOUNT_BYCHOICE:
		default:{
			boolean welded = usaddle && usaddle->cursed && !is_weldproof_mon(u.urider);
			boolean failed = welded || !have_spot;
			if(is_silent(youracedata)) {
				You("%sshake off %s.", failed ? "try to " : "", mon_nam(mtmp));
			} else {
				You("direct %s to dismount.", mon_nam(mtmp));
			}
			if(welded){
				pline("But the saddle %s cursed!",
					usaddle->bknown ? "is" : "seems to be");
				usaddle->bknown = TRUE;
				return;
			}
			if(!have_spot){
				pline("But there isn't anywhere for %s to stand.", mon_nam(mtmp));
				return;
			}
		}
	}
	/* Release the rider */
	boolean was_flying = Flying;
	EFlying &= ~W_RIDER;
	if(was_flying && !Flying)
		(void) float_down(0L, 0L);
	u.urider = 0;

	if(reason == DISMOUNT_BONES){
		if(have_spot)
			rloc_to(mtmp, cc.x, cc.y);
		else
			(void) rloc(mtmp, FALSE);
		return;
	}
	if(!DEADMONSTER(mtmp) || MIGRATINGMONSTER(mtmp)){
		if(have_spot)
			rloc_to(mtmp, cc.x, cc.y);
		else
			(void) rloc(mtmp, FALSE);
		if(mtmp->mx == u.ux && mtmp->my == u.uy){
			mondied(mtmp);
		}
	}
}

void
place_monster(mon, x, y)
struct monst *mon;
int x, y;
{
	if(	(mon->deadmonster&DEADMONSTER_PURGE) && !(mon->deadmonster&DEADMONSTER_DEAD)){
		mon->deadmonster = 0;
		pline("Bad deadmonster state detected (and fixed)");
	}
    if (mon == u.usteed || mon == u.urider ||
	    /* special case is for convoluted vault guard handling */
	    (DEADMONSTER(mon) && !(mon->isgd && x == 0 && y == 0))) {
	impossible("placing %s onto map?",
		   (mon == u.usteed) ? "steed" : (mon == u.urider) ? "rider" : "defunct monster");
	return;
    }
    mon->mx = x, mon->my = y;
    level.monsters[x][y] = mon;
//	pline("%d",u.umonster); O_o that was a strange series of bugs....
	// if (opaque(mon->data) && (!mon->minvis || HSee_invisible || ESee_invisible || ((!Race_if(PM_INCANTIFIER) || Upolyd) && mon_resistance(&youmonst,SEE_INVIS)) ))
	// pline("%d\n",mon->mtyp);
	if (!loading_mons && opaque(&mons[mon->mtyp]) && (!mon->minvis || ((u.ux || u.uy) && See_invisible(mon->mx,mon->my))))
		block_point(x,y);
}

#endif /* STEED */

/*steed.c*/
