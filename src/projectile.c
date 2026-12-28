#include "hack.h"
#include "mattkbp.h"
#include "xhity.h"

/* state of a single projectile in flight */
struct projectile_flight {
	struct monst * magr;		/* creature responsible for the projectile; may be null */
	struct obj * thrownobj;		/* the projectile; null once destroyed or taken */
	struct obj * launcher;		/* what fired it; may be null */
	struct trap * trap;			/* trap that fired it; may be null */
	void * vpointer;			/* launcher or trap, as passed to hmon; type based on hmoncode */
	int hmoncode;
	struct monst * mdef;		/* creature at the last position processed; may be null */
	int initx, inity;			/* where it was launched from */
	coord pos;					/* current position */
	coord drawn_at;				/* where it was last drawn, if is_drawn */
	int dx, dy;
	int range;					/* remaining range */
	int initrange;				/* starting range; adjusted when reflected */
	int boomerang_init;			/* index into xdir[]/ydir[] of a boomerang's starting direction */
	int result;					/* MM_* flags from the last creature it interacted with */
	long old_wep_mask;			/* owornmask of the ammo just before it was fired */
	Bitfield(forcedestroy, 1);	/* destroy it at the end of its flight */
	Bitfield(impaired, 1);		/* thrower is in no state to catch it */
	Bitfield(returning, 1);		/* should magically return to magr */
	Bitfield(is_wheel, 1);		/* is a spinning breaking wheel */
	Bitfield(firstmove, 1);		/* hasn't left its launch position yet */
	Bitfield(in_flight, 1);		/* still needs stepping (volleys only) */
	Bitfield(is_drawn, 1);		/* is on the screen (volleys only) */
	Bitfield(u_was_twoweap, 1);	/* you were two-weaponing just before it was fired */
	Bitfield(u_was_swallowed, 1);	/* you were swallowed just before it was fired */
};

STATIC_DCL boolean FDECL(begin_projectile_flight, (struct projectile_flight *, struct monst *, struct obj *, void *, int, int, int, int, int, int, int, boolean, boolean));
STATIC_DCL boolean FDECL(step_projectile_flight, (struct projectile_flight *));
STATIC_DCL void FDECL(finish_projectile_flight, (struct projectile_flight *));
STATIC_DCL void FDECL(disown_if_shooter_dead, (struct projectile_flight *));
STATIC_DCL void FDECL(erase_volley_shot, (struct projectile_flight *));
STATIC_DCL void FDECL(draw_volley, (struct projectile_flight *, int));
STATIC_DCL void FDECL(do_digging_projectile, (struct monst *, struct obj *, int, int));
STATIC_DCL void FDECL(destroy_projectile, (struct monst *, struct obj *));
STATIC_DCL void FDECL(end_projectile, (struct projectile_flight *));
STATIC_DCL void FDECL(projectile_hits_floor, (struct projectile_flight *));
STATIC_DCL int FDECL(projectile_attack, (struct projectile_flight *));
STATIC_DCL void FDECL(spread_direction, (int, int *, int *));
STATIC_DCL int FDECL(shoot_spread, (struct monst *, struct obj *, struct obj *, int, int, int, int, boolean));
STATIC_DCL boolean FDECL(spread_endangers_friends, (struct monst *, int, int));
STATIC_DCL boolean FDECL(mfire_raygun, (struct monst *, struct monst *, struct obj *, int, int));
STATIC_DCL void FDECL(quest_art_swap, (struct obj **, struct monst *));
STATIC_DCL void FDECL(sho_obj_return, (struct obj *, int, int));
STATIC_DCL void FDECL(return_thrownobj, (struct projectile_flight *));
STATIC_DCL void FDECL(toss_up, (struct obj *, boolean));
STATIC_DCL boolean FDECL(misthrow, (struct monst *, struct obj *, struct obj *, boolean, int *, int *, int *));
STATIC_DCL boolean FDECL(aerodynamic_projectile, (struct obj *, struct obj *));
STATIC_DCL boolean FDECL(wheel_bounce_target, (struct monst *, int, int, int, int, int *, int *));
STATIC_DCL struct obj * FDECL(blaster_ammo, (struct obj *));

/* grab some functions from dothrow.c */
extern boolean FDECL(quest_arti_hits_leader, (struct obj *, struct monst *));
extern int FDECL(gem_accept, (struct monst *, struct obj *));
extern void FDECL(check_shop_obj, (struct obj *, XCHAR_P, XCHAR_P, BOOLEAN_P));
extern void FDECL(breakmsg, (struct obj *, BOOLEAN_P));
extern void FDECL(breakobj, (struct obj *, XCHAR_P, XCHAR_P, BOOLEAN_P, BOOLEAN_P));
extern void NDECL(autoquiver);

/* Keep ammo pointer sane whilst multishotting.
 * If merging ammo into a new stack, pass the new stack into merge (otherwise leave as null)
 */
void
interrupt_multishot(ammo, merge)
struct obj * ammo;
struct obj * merge;
{
	if (ammo != m_shot.x)
		return;
	m_shot.x = merge;
}


/* Starts a projectile's flight, filling in pf. Returns FALSE if the projectile was fully dealt
 * with instead of entering flight; pf->result is valid either way. */
STATIC_OVL boolean
begin_projectile_flight(
	struct projectile_flight * pf,
	struct monst * magr,			/* Creature responsible for the projectile. Can be non-existant. */
	struct obj * ammo,				/* Projectile object. Must exist. May be in an inventory, or free, or anywhere. */
	void * vpointer,				/* additional /whatever/, type based on hmoncode. */
	int hmoncode,					/* what kind of pointer is vpointer, and what is it doing? (hack.h) */
	int initx, int inity,			/* Where the projectile originates from. Does not hit this location. */
	int dx, int dy, int dz,			/* Direction of projectile's movement */
	int initrange,					/* Maximum range for projectile */
	boolean forcedestroy,			/* TRUE if projectile should be forced to be destroyed at the end */
	boolean impaired				/* TRUE if throwing/firing slipped OR magr is confused/stunned/etc */
)
{
	boolean youagr = (magr && magr == &youmonst);
	boolean onlyone;					/* if ammo only consists of pf->thrownobj */
	boolean fired = (hmoncode & HMON_FIRED);
	boolean kicked = (hmoncode & HMON_KICKED);
	struct trap * trap = (struct trap *)((hmoncode & HMON_TRAP) ? vpointer : 0);
	/* trap takes precedence over launcher */
	struct obj * launcher = (struct obj *)((fired && !trap) ? vpointer : 0);

	(void) memset((genericptr_t)pf, 0, sizeof(struct projectile_flight));
	pf->magr = magr;
	pf->vpointer = vpointer;
	pf->hmoncode = hmoncode;
	pf->launcher = launcher;
	pf->trap = trap;
	pf->initx = initx;
	pf->inity = inity;
	pf->pos.x = initx;
	pf->pos.y = inity;
	pf->dx = dx;
	pf->dy = dy;
	pf->range = initrange;
	pf->initrange = initrange;
	pf->forcedestroy = forcedestroy ? TRUE : FALSE;
	pf->impaired = impaired ? TRUE : FALSE;
	pf->firstmove = TRUE;
	pf->result = MM_MISS;
	bhitpos = pf->pos;

	if (!ammo) {
		/* if we are out of ammo, can't fire */
		return FALSE;
	}
	if (launcher && !fired) {
		impossible("projectile() called with launcher but not fired?");
		return FALSE;
	}
	/* save some details like if the player was twoweaponing and what slot the object was in */
	pf->u_was_twoweap = u.twoweap ? TRUE : FALSE;
	pf->u_was_swallowed = u.uswallow ? TRUE : FALSE;
	pf->old_wep_mask = ammo->owornmask;

	/* First, create thrownobj */
	{
		int n_to_throw = 1;

		/* gold should throw the full amount; splitting was done when selsecting quan to throw */
		if (ammo->oclass == COIN_CLASS) {
			n_to_throw = ammo->quan;
			m_shot.n = 1;
		}

		/* Fluorite Octahedron has obj->quan >1 possible */
		if (m_shot.i && (m_shot.o == ammo->otyp) && (ammo->oartifact == ART_FLUORITE_OCTAHEDRON) && !m_shot.s) {
			n_to_throw = ammo->where != OBJ_FREE ? m_shot.n : ammo->quan;
			m_shot.n = 1;
		}

		/* Blasters create ammo as needed */
		/* we also need to leave the ammo object left behind so it can be cleaned up */
		if (launcher && is_blaster(launcher)) {
			if (launcher->ovar1_charges > 0) {
				launcher->ovar1_charges--;
				ammo->quan++;
			}
			else {
				/* out of charge! */
				return FALSE;
			}
		}

		if (ammo->quan > n_to_throw) {
			/* split off 1 object */
			pf->thrownobj = splitobj(ammo, n_to_throw);
			onlyone = FALSE;
		}
		else {
			/* there is just the one being thrown */
			pf->thrownobj = ammo;
			onlyone = TRUE;
		}
	}

	/* quality-of-life: auto-spin a stationary breaking wheel when thrown by a
	 * magic-resistant or unholy PC with enough insight to benefit from it */
	if (youagr
		&& pf->thrownobj->otyp == BREAKING_WHEEL
		&& pf->thrownobj->ovar1_wheelspeed == 0
		&& Insight >= 20
		&& (Antimagic || hates_unholy(youracedata))
	) {
		pf->thrownobj->ovar1_wheelspeed = 1;
		start_timer(20L, TIMER_OBJECT, SLOW_WHEEL, (genericptr_t)pf->thrownobj);
		update_inventory();
	}

	pf->is_wheel = (pf->thrownobj->otyp == BREAKING_WHEEL && pf->thrownobj->ovar1_wheelspeed > 0) || (pf->thrownobj->oartifact == ART_AMALGAMATED_SKIES && artinstance[ART_SKY_REFLECTED].ZerthOtyp == BREAKING_WHEEL);

	/* clean up where it came from */
	switch (pf->thrownobj->where)
	{
	case OBJ_FREE:		/* object not attached to anything */
		/* nothing required */
		break;
	case OBJ_FLOOR:		/* object on floor */
		obj_extract_self(pf->thrownobj);
		break;
	case OBJ_INVENT:	/* object in the hero's inventory */
		if (onlyone) {
			if (pf->thrownobj->owornmask)
				remove_worn_item(pf->thrownobj, FALSE);
		}
		freeinv(pf->thrownobj);
		break;
	case OBJ_MINVENT:	/* object in a monster inventory */
		if (!magr) {
			impossible("thrownobj in monster's inventory with no monster?");
			return FALSE;
		}
		if (onlyone) {
			if (MON_WEP(magr) == pf->thrownobj) {
				setmnotwielded(magr, pf->thrownobj);
				MON_NOWEP(magr);
			}
			if (MON_SWEP(magr) == pf->thrownobj) {
				setmnotwielded(magr, pf->thrownobj);
				MON_NOSWEP(magr);
			}
		}
		m_freeinv(pf->thrownobj);
		break;
	default:			/* object elsewhere (migrating? contained?) */
		impossible("unhandled where of thrown item, %d", pf->thrownobj->where);
		break;
	}
	pf->thrownobj->owornmask &= ~(W_CHAIN|W_BALL);	/* balls and chains are still attached, other objects aren't*/
	/* set that it was thrown... if the player threw it */
	if (youagr && !(hmoncode & HMON_KICKED)) {
		pf->thrownobj->was_thrown = TRUE;
	}

	/* some thrownobj should just reappear in your bag a while later */
	if (youagr && fired && (
		pf->thrownobj->oartifact == ART_SUNBEAM ||
		pf->thrownobj->oartifact == ART_MOONBEAM ||
		(launcher && launcher->oartifact == ART_EPOCH_S_CURVE)
		)) {
		int delay = rnd(20)+2;
		if (launcher && launcher->oartifact == ART_EPOCH_S_CURVE)
			delay = min(delay, 5);
		if (pf->thrownobj->oartifact)
			delay += rnz(10);
		stop_timer(RETURN_AMMO, pf->thrownobj->timed);	// if it's already timed to do so, replace old timer
		start_timer(delay, TIMER_OBJECT, RETURN_AMMO, (genericptr_t)pf->thrownobj);
	}

	/* determine if thrownobj should return (like Mjollnir) */
	if(magr && !(hmoncode & HMON_KICKED) && !forcedestroy){
		if ((pf->thrownobj->oartifact == ART_MJOLLNIR && (youagr ? (Role_if(PM_VALKYRIE)) : magr ? (magr->mtyp == PM_VALKYRIE) : FALSE)) ||
			(pf->thrownobj->oartifact == ART_AXE_OF_THE_DWARVISH_LORDS && (youagr ? (Race_if(PM_DWARF)) : magr ? (is_dwarf(magr->data)) : FALSE)) ||
			arti_returning(pf->thrownobj) ||
			(youagr && Role_if(PM_KENSEI) && (Race_if(PM_GITHYANKI) || Race_if(PM_GITHZERAI) )
				&& objects[pf->thrownobj->otyp].oc_merge && pf->thrownobj->oclass == WEAPON_CLASS && !is_ammo(pf->thrownobj)
			) ||
			check_oprop(pf->thrownobj, OPROP_RETRW) ||
			(youagr && pf->is_wheel && Insight >= 20)
		) {
			pf->returning = TRUE;
			if(uandroid && youagr && pf->impaired){
				/*Use intrinsic, error proof throwing ability*/
				pf->range = pf->range/2 + 1;
				pf->initrange = pf->initrange/2 + 1;
				pf->impaired = FALSE; //always catch
			}
		}
		else if(uandroid && youagr && !(
			(launcher) || /* no returning fired ammo */
			(forcedestroy) || /* no temporary ammo */
			(uball == pf->thrownobj) || /* Not the ball (it clears wornmask and does special stuff anyway) */
			(pf->thrownobj->oartifact == ART_FLUORITE_OCTAHEDRON && pf->thrownobj->quan > 1)	/* no multithrown fluorite octet for balance reasons */
		)){
			pf->returning = TRUE;
			pf->range = pf->range/2 + 1;
			pf->initrange = pf->initrange/2 + 1;
			pf->impaired = FALSE; //always catch
		}
	}

	/* player exercises STR just be throwing heavy things */
	if (youagr && !launcher && !(hmoncode & HMON_KICKED) && (
		is_boulder(pf->thrownobj) ||
		pf->thrownobj->otyp == BALL
		))
	{
		exercise(A_STR, TRUE);
	}

	/* if the player is swallowed, projectile is guaranteed to hit engulfer and no more */
	if (youagr && u.uswallow) {
		pf->mdef = u.ustuck;
		bhitpos.x = x(pf->mdef);
		bhitpos.y = y(pf->mdef);
		pf->result = projectile_attack(pf);
		end_projectile(pf);
		return FALSE;
	}

	/* z direction */
	boolean explodes = (
		pf->thrownobj->otyp == ROCKET ||
		pf->thrownobj->otyp == BLASTER_BOLT ||
		pf->thrownobj->otyp == HEAVY_BLASTER_BOLT ||
		pf->thrownobj->otyp == CARCOSAN_BOLT ||
		(fired && is_grenade(pf->thrownobj))
	);
	if (dz < 0) {
		/* up -- PLAYER ONLY */
		/* random slips can cause projectiles to go down, though */

		/* if we are outdoors... */
		if (In_outdoors(&u.uz)) {
			/* some projectiles will explode mid-air */
			if (explodes) {
				pline("%s explodes harmlessly far up in the air.", Doname2(pf->thrownobj));
				obfree(pf->thrownobj, 0);
				return FALSE;
			}
			/* or go silently */
			else if (pf->thrownobj->otyp == LASER_BEAM) {
				obfree(pf->thrownobj, 0);
				return FALSE;
			}
		}
		/* or if we are indoors... */
		else {
			/* some projectiles will always hit the ceiling */
			if (explodes) {
				pline("%s the %s and explodes!", Tobjnam(pf->thrownobj, "hit"), ceiling(bhitpos.x, bhitpos.y));
				destroy_projectile(magr, pf->thrownobj);
				return FALSE;
			}
			/* or have special effects */
			else if (pf->thrownobj->otyp == LASER_BEAM) {
				obfree(pf->thrownobj, 0);
				/* loosen a rock from the ceiling */
				zap_dig(-1, -1, -1);	/* assumes player */
				return FALSE;
			}
		}

		/* other fired bullets should always disappear without a message */
		if (fired && (is_bullet(pf->thrownobj) && pf->thrownobj->otyp != BLOOD_SPEAR)) {
			obfree(pf->thrownobj, 0);
			return FALSE;
		}

		/* weapon might return to your hand */
		if (pf->returning && !pf->impaired) {
			const char * location = (pf->old_wep_mask&W_WEP) ? body_part(HAND) : (pf->old_wep_mask&W_QUIVER) ? "quiver" : "pack";
			if (!In_outdoors(&u.uz))
				pline("%s the %s and returns to your %s!", Tobjnam(pf->thrownobj, "hit"), ceiling(bhitpos.x, bhitpos.y), location);
			else 
				pline("%s to your %s!", Tobjnam(pf->thrownobj, "return"), location);
			return_thrownobj(pf);
			return FALSE;
		}

		/* otherwise do the standard (player-only) toss upwards */
		if (!(Weightless || Underwater || Is_waterlevel(&u.uz))) {
			/* toss_up() starts a new flight, which must know if this is your ball */
			pf->thrownobj->owornmask |= (pf->old_wep_mask&(W_CHAIN|W_BALL));
			toss_up(pf->thrownobj, forcedestroy);
			return FALSE;
		}
		end_projectile(pf);
		return FALSE;
	}
	else if (dz > 0) {
		/* down */
		/* random slips can cause projectiles to go down, though */

		/* returning weapons don't return when thrown downwards */

		/* some projectiles have special effects */
		if (explodes) {
			if (youagr || couldsee(bhitpos.x, bhitpos.y))
				pline("%s the %s and explodes!", Tobjnam(pf->thrownobj, "hit"), surface(bhitpos.x, bhitpos.y));
			destroy_projectile(magr, pf->thrownobj);
			return FALSE;
		}
		/* or have special effects */
		else if (pf->thrownobj->otyp == LASER_BEAM) {
			obfree(pf->thrownobj, 0);
			/* no, you can't use this for quick escapes */
			if (youagr && !Weightless) {
				pline("The laser beam is absorbed by the %s.", surface(bhitpos.x, bhitpos.y));
			}
			return FALSE;
		}
		/* other fired bullets should specifically disappear without a message */
		else if (fired && (is_bullet(pf->thrownobj) && pf->thrownobj->otyp != BLOOD_SPEAR)) {
			obfree(pf->thrownobj, 0);
			return FALSE;
		}
		/* Projectile hits floor. This calls end_projectile() */
		projectile_hits_floor(pf);
		return FALSE;
	}

	/* initialize boomerang thrown direction */
	if (is_boomerang(pf->thrownobj) && !kicked && magr) {
		for (pf->boomerang_init = 0; pf->boomerang_init < 8; pf->boomerang_init++)
		if (xdir[pf->boomerang_init] == dx && ydir[pf->boomerang_init] == dy)
			break;
	}

	return TRUE;
}

/* Clears the projectile's shooter and launcher if the shooter has died. */
STATIC_OVL void
disown_if_shooter_dead(struct projectile_flight * pf)
{
	if (!pf->magr || !DEADMONSTER(pf->magr))
		return;

	pf->magr = (struct monst *)0;
	if (pf->launcher) {
		pf->launcher = (struct obj *)0;
		pf->vpointer = (void *)0;
	}
}

/* Processes a projectile at its current position, then moves it one square if nothing stopped it.
 * Returns TRUE if it is still in flight. */
STATIC_OVL boolean
step_projectile_flight(struct projectile_flight * pf)
{
	disown_if_shooter_dead(pf);

	struct monst * magr = pf->magr;
	struct obj * launcher = pf->launcher;
	struct trap * trap = pf->trap;
	int hmoncode = pf->hmoncode;
	boolean youagr = (magr && magr == &youmonst);
	boolean fired = (hmoncode & HMON_FIRED);
	boolean kicked = (hmoncode & HMON_KICKED);

	bhitpos = pf->pos;

	/* boomerangs: change dx/dy to make signature circle */
	if (is_boomerang(pf->thrownobj) && !kicked && magr) {
		/* assumes boomerangs always start with 10 range */
		/* don't worry about the math; it works */
		pf->dx = xdir[((10-pf->range) - (10-pf->range+4)/5 + pf->boomerang_init) % 8];
		pf->dy = ydir[((10-pf->range) - (10-pf->range+4)/5 + pf->boomerang_init) % 8];
		/* TODO: spinny glyphs for all possible boomerangs? */
		/* by not doing the spinny )()()( nonsense we can easily show a properly silver chakram */
	}

	/* priority order: */
	/* pickaxes in shops special case */
	/* space has monster and is not initxy */
	/* space has sink/wall and is not initxy */
	/* space has pool/lava */
	/* space ahead has wall and no monster */
	/* space ahead has iron bars and no monster */
	/* heavy iron ball specific checks */
	/* out of range */
	/* actually move the projectile */

	if ((is_pick(pf->thrownobj)) &&
		(inside_shop(bhitpos.x, bhitpos.y)) &&
		(shkcatch(pf->thrownobj, bhitpos.x, bhitpos.y))) {
		/* shopkeeper caught it */
		pf->thrownobj = NULL;
		goto flight_over;
	}

	/* projectile is on a creature (except for the first time its moved, unless it's a 0-range projectile) */
	if ((!pf->firstmove || pf->initrange == 0) &&
		(pf->mdef = creature_at(bhitpos.x, bhitpos.y)))
	{
		/* dart/arrow traps hit your steed or rider some of the time */
		if (trap
			&& (pf->mdef == &youmonst)
			&& (u.usteed || u.urider)
			&& (trap->ttyp == DART_TRAP || trap->ttyp == ARROW_TRAP)
			&& !rn2(2)
			) {
			pf->mdef = u.usteed ? u.usteed : u.urider;
		}

		pf->result = projectile_attack(pf);
		bhitpos = pf->pos;	/* effects of the hit may have changed it */
		if(kicked && youagr)
			u.uattked = TRUE;
		/* a bow kensei's shot at a target counts as an attack in the firing direction, once per volley */
		else if(youagr && fired && launcher && pf->mdef != &youmonst
			&& Role_if(PM_KENSEI) && u.role_variant == ART_SUN_S_BOW && is_kensei_weapon(launcher)
		)
			u.uattked = TRUE;

		/* stop on hit? */
		if (!pf->thrownobj)
			goto flight_over;	/* projectile was destroyed */
		else if (pf->result & MM_REFLECT) {
			/* projectile was reflected */
			/* go directly to next movement of projectile */
			goto move_projectile;
		}
		else if (is_boulder(pf->thrownobj)) {
			if (pf->result)
				pf->range /= 2;	/* continue with less range on hit; keep going on miss */
		}
		else if (fired && launcher && launcher->oartifact == ART_UNSTOPPABLE) {
			pf->range -= 1;	/* bolt pierces, but goes slightly less far */
		}
		else if (
			pf->thrownobj->otyp == BLASTER_BOLT ||
			pf->thrownobj->otyp == HEAVY_BLASTER_BOLT ||
			pf->thrownobj->otyp == CARCOSAN_BOLT ||
			pf->thrownobj->otyp == LASER_BEAM) {
			if (pf->result)
				goto flight_over;	/* stop on hit; keep going on miss */
		}
		else if (youagr && pf->is_wheel && Insight >= 40) {
			int new_dx, new_dy;
			if (wheel_bounce_target(pf->mdef, bhitpos.x, bhitpos.y, pf->dx, pf->dy, &new_dx, &new_dy)) {
				pf->dx = new_dx;
				pf->dy = new_dy;
				goto move_projectile;
			}
			goto flight_over;
		}
		else
			goto flight_over;	/* stop on hit or miss */
	}

	/* projectile is on a sink (it "sinks" down) or is on a non-allowable square */
	if ((pf->range != pf->initrange || pf->initrange == 0) &&
		((!ZAP_POS(levl[bhitpos.x][bhitpos.y].typ)) ||
		(closed_door(bhitpos.x, bhitpos.y) && !IS_BARS(bhitpos.x, bhitpos.y)) ||
		(IS_SINK(levl[bhitpos.x][bhitpos.y].typ))))
	{
		pf->range = 0;
	}

	/* projectile is over a pool/lava and was kicked */
	if ((hmoncode & HMON_KICKED) && (
		is_pool(bhitpos.x, bhitpos.y, TRUE) ||
		is_lava(bhitpos.x, bhitpos.y)
		))
	{
		pf->range = 0;
	}

	/* save range before potential wall stops; used to restore on bounce */
	int saved_range = pf->range;

	/* space ahead has wall and no monster */
	if (!isok(bhitpos.x + pf->dx, bhitpos.y + pf->dy) ||
		((!ZAP_POS(levl[bhitpos.x + pf->dx][bhitpos.y + pf->dy].typ) ||
			(closed_door(bhitpos.x + pf->dx, bhitpos.y + pf->dy) && !IS_BARS(bhitpos.x + pf->dx, bhitpos.y + pf->dy))) &&
		!m_at(bhitpos.x+pf->dx, bhitpos.y+pf->dy)))
	{
		do_digging_projectile(magr, pf->thrownobj, pf->dx, pf->dy);
		pf->range = 0;
		if (youagr && pf->thrownobj && pf->is_wheel && Insight >= 40) {
			int new_dx, new_dy;
			if (wheel_bounce_target((struct monst *)0, bhitpos.x, bhitpos.y,
				pf->dx, pf->dy, &new_dx, &new_dy)
			) {
				pf->dx = new_dx; pf->dy = new_dy;
				pf->range = saved_range;
				goto move_projectile;
			}
		}
	}
	/* space ahead has iron bars (or a closed/locked barred door) and no monster */
	/* 1/5 chance for 'small' objects (see hits_bars), unless if launched from right beside the iron bars */
	if (isok(bhitpos.x + pf->dx, bhitpos.y + pf->dy) &&
		IS_BARS(bhitpos.x + pf->dx, bhitpos.y + pf->dy) &&
		!m_at(bhitpos.x + pf->dx, bhitpos.y + pf->dy) &&
		hits_bars(
			/* object fired   */ &pf->thrownobj,
			/* current coords */ bhitpos.x, bhitpos.y,
			/* force hit?     */ Is_illregrd(&u.uz) || ((bhitpos.x == pf->initx && bhitpos.y == pf->inity) ? 0 : !rn2(5)),
			/* player caused  */ (magr == &youmonst))
		) {
		if (pf->thrownobj)
			do_digging_projectile(magr, pf->thrownobj, pf->dx, pf->dy);
		pf->range = 0;
		if (youagr && pf->thrownobj && pf->is_wheel && Insight >= 40) {
			int new_dx, new_dy;
			if (wheel_bounce_target((struct monst *)0, bhitpos.x, bhitpos.y,
				pf->dx, pf->dy, &new_dx, &new_dy)
			) {
				pf->dx = new_dx; pf->dy = new_dy;
				pf->range = saved_range;
				goto move_projectile;
			}
		}
	}

	/* limit range of iron balls so hero won't make an invalid move */
	if (pf->range > 0 && pf->thrownobj && pf->thrownobj->otyp == BALL) {
		struct obj *bobj;
		struct trap *t;
		if ((bobj = boulder_at(bhitpos.x, bhitpos.y)) != 0) {
			if (cansee(bhitpos.x, bhitpos.y))
				pline("%s hits %s.",
				The(distant_name(pf->thrownobj, xname)), an(xname(bobj)));
			pf->range = 0;
		}
		else if (pf->thrownobj == uball) {
			if (!test_move(bhitpos.x - pf->dx, bhitpos.y - pf->dy, pf->dx, pf->dy, TEST_MOVE)) {
				/* nb: it didn't hit anything directly */
				if (cansee(bhitpos.x, bhitpos.y)) {
					pline("%s jerks to an abrupt halt.",
						The(distant_name(pf->thrownobj, xname))); /* lame */
				}
				pf->range = 0;
			}
			else if (In_sokoban(&u.uz) && (t = t_at(bhitpos.x, bhitpos.y)) != 0 &&
				(t->ttyp == PIT || t->ttyp == SPIKED_PIT ||
				t->ttyp == HOLE || t->ttyp == TRAPDOOR)) {
				/* hero falls into the trap, so ball stops */
				pf->range = 0;
			}
		}
	}

move_projectile:
	/* no projectile -- something destroyed it */
	if (!pf->thrownobj)
	{
		goto flight_over;
	}

	if (pf->range < 1)
		goto flight_over;

	/* got past everything, move the projectile */
	pf->firstmove = FALSE;
	pf->range--;
	bhitpos.x += pf->dx;
	bhitpos.y += pf->dy;
	pf->pos = bhitpos;
	return TRUE;

flight_over:
	pf->pos = bhitpos;
	return FALSE;
}

/* Returns a projectile whose flight is over to its thrower, or lands or destroys it at its final
 * position. The projectile may already be gone. */
STATIC_OVL void
finish_projectile_flight(struct projectile_flight * pf)
{
	disown_if_shooter_dead(pf);

	struct monst * magr = pf->magr;
	boolean youagr = (magr && magr == &youmonst);

	bhitpos = pf->pos;

	/* some artifacts magically return to the location they were thrown from */
	if (pf->returning && pf->thrownobj) {
		/* show object's return flight */
		sho_obj_return(pf->thrownobj, pf->initx, pf->inity);
		/* move it */
		bhitpos.x = pf->initx;
		bhitpos.y = pf->inity;
		/* check to see if magr is still there */
		if (magr && x(magr) == bhitpos.x && y(magr) == bhitpos.y)
		{
			/* attempt to catch it */
			if (!pf->impaired) {
				const char * location = (pf->old_wep_mask&W_WEP) ? body_part(HAND) : (pf->old_wep_mask&W_QUIVER) ? "quiver" : "pack";
				/* success */
				if (youagr) {
					pline("%s to your %s!", Tobjnam(pf->thrownobj, "return"), location);
				}
				return_thrownobj(pf);
			}
			else {
				/* failure */
				if (youagr) {
					if (rn2(2)) {
						pline(Blind ? "%s lands %s your %s." :
							"%s back to you, landing %s your %s.",
							Blind ? Something : Tobjnam(pf->thrownobj, "return"),
							Levitation ? "beneath" : "at",
							makeplural(body_part(FOOT)));
					}
					else {
						pline(Blind ? "%s your %s!" :
							"%s back toward you, hitting your %s!",
							Tobjnam(pf->thrownobj, Blind ? "hit" : "fly"),
							body_part(ARM));
						/* object now hits you -- ouch! */
						(void)hmon_general(magr, magr, (struct attack *)0, (struct attack *)0, &pf->thrownobj, (void *)0, HMON_PROJECTILE|HMON_FIRED, 0, 0, TRUE, 0, FALSE, -1);
					}
					/* end copy */
				}
				end_projectile(pf);
			}
			return;
		}
		/* else just drop it on the floor */
	}

	/* end the projectile */
	end_projectile(pf);
}

/* projectile()
 *
 * Omnibus projectile firing function
 *
 * returns MM_HIT/MM_DEF_DIED-etc values IF it hit a creature, otherwise returns MM_MISS (0).
 *
 * Weightlessness/hurtling must be dealt with outside of this function;
 * it does not assume magr is actually firing the projectile themselves
 */
int
projectile(
	struct monst * magr,			/* Creature responsible for the projectile. Can be non-existant. */
	struct obj * ammo,				/* Projectile object. Must exist. May be in an inventory, or free, or anywhere. */
	void * vpointer,				/* additional /whatever/, type based on hmoncode. */
	int hmoncode,					/* what kind of pointer is vpointer, and what is it doing? (hack.h) */
	int initx,						/* x; Where the projectile originates from. Does not hit this location. */
	int inity,						/* y; Where the projectile originates from. Does not hit this location. */
	int dx,							/* x; Direction of projectile's movement */
	int dy,							/* y; Direction of projectile's movement */
	int dz,							/* z; Direction of projectile's movement */
	int initrange,					/* Maximum range for projectile */
	boolean forcedestroy,			/* TRUE if projectile should be forced to be destroyed at the end */
	boolean verbose,				/* TRUE if messages should be printed even if the player can't see what happened */
	boolean impaired				/* TRUE if throwing/firing slipped OR magr is confused/stunned/etc */
)
{
	struct projectile_flight pf;

	if (!begin_projectile_flight(&pf, magr, ammo, vpointer, hmoncode, initx, inity, dx, dy, dz, initrange, forcedestroy, impaired))
		return pf.result;

	if (!pf.thrownobj->dknown && cansee(initx, inity)) {
		pf.thrownobj->dknown = 1;
	}
	/* set projectile glyph to show */
	tmp_at(DISP_FLASH, obj_to_glyph(pf.thrownobj));

	while (step_projectile_flight(&pf)) {
		if (!pf.thrownobj->dknown && cansee(pf.pos.x, pf.pos.y)) {
			pf.thrownobj->dknown = 1;
			tmp_at(DISP_END, 0);
			tmp_at(DISP_FLASH, obj_to_glyph(pf.thrownobj));
		}
		tmp_at(pf.pos.x, pf.pos.y);
		if (cansee(pf.pos.x, pf.pos.y))
			delay_output();
	}
	/* end glyph showing */
	tmp_at(DISP_END, 0);

	finish_projectile_flight(&pf);
	return pf.result;
}

/* Removes a volley's projectile from the screen, if it is there. */
STATIC_OVL void
erase_volley_shot(struct projectile_flight * pf)
{
	if (!pf->is_drawn)
		return;
	pf->is_drawn = FALSE;
	newsym(pf->drawn_at.x, pf->drawn_at.y);
}

/* Redraws all of a volley's projectiles that are in flight, and pauses if you can see any of them. */
STATIC_OVL void
draw_volley(struct projectile_flight * flights, int nshots)
{
	boolean any_drawn = FALSE;
	int i;

	/* erase them all first, so that none erases another's new position */
	for (i = 0; i < nshots; i++)
		erase_volley_shot(&flights[i]);

	for (i = 0; i < nshots; i++) {
		struct projectile_flight * pf = &flights[i];

		if (!pf->in_flight || !isok(pf->pos.x, pf->pos.y) || !cansee(pf->pos.x, pf->pos.y))
			continue;
		pf->thrownobj->dknown = 1;
		show_glyph(pf->pos.x, pf->pos.y, obj_to_glyph(pf->thrownobj));
		pf->drawn_at = pf->pos;
		pf->is_drawn = TRUE;
		any_drawn = TRUE;
	}
	if (any_drawn) {
		flush_screen(0);
		delay_output();
	}
}

/* Fires several projectiles simultaneously. Returns the combined MM_* flags of everything they hit. */
int
projectile_volley(
	struct monst * magr,			/* Creature responsible for the volley. Can be non-existant. */
	struct volley_shot * shots,
	int nshots,
	int hmoncode,					/* what kind of pointer is each shot's vpointer, and what is it doing? (hack.h) */
	boolean forcedestroy			/* TRUE if projectiles should be forced to be destroyed at the end */
)
{
	struct projectile_flight * flights;
	short save_shot_otyp = m_shot.o;
	int nflying = 0;
	int result = MM_MISS;
	int i;

	if (nshots < 1)
		return MM_MISS;

	/* suppress "the 2nd arrow" in messages */
	m_shot.o = STRANGE_OBJECT;

	flights = (struct projectile_flight *) alloc(nshots * sizeof(struct projectile_flight));
	(void) memset((genericptr_t)flights, 0, nshots * sizeof(struct projectile_flight));

	for (i = 0; i < nshots; i++) {
		struct volley_shot * shot = &shots[i];
		boolean in_flight = begin_projectile_flight(&flights[i], magr, shot->ammo, shot->vpointer, hmoncode,
			shot->x, shot->y, shot->dx, shot->dy, shot->dz, shot->range, forcedestroy, shot->impaired);

		flights[i].in_flight = in_flight;
		if (in_flight)
			nflying++;
		else
			result |= flights[i].result;
	}

	while (nflying > 0) {
		for (i = 0; i < nshots; i++) {
			struct projectile_flight * pf = &flights[i];

			if (!pf->in_flight)
				continue;
			pf->in_flight = step_projectile_flight(pf);
			result |= (pf->result & ~MM_REFLECT);
			if (pf->in_flight)
				continue;
			nflying--;
			erase_volley_shot(pf);
			finish_projectile_flight(pf);
		}
		draw_volley(flights, nshots);
	}

	free((genericptr_t)flights);
	m_shot.o = save_shot_otyp;
	return result;
}

/*
 * do_digging_projectile()
 *
 * Called when the projectile has been stopped by iron bars or some non-ZAP_POS.
 * Some projectiles perform a digging operation.
 */
void
do_digging_projectile(magr, thrownobj, dx, dy)
struct monst * magr;			/* Creature responsible for the projectile. Might not exist. */
struct obj * thrownobj;			/* Projectile object. Must be free. Will no longer exist after this function. */
int dx;							/* */
int dy;							/* */
{
	boolean youagr = (magr && (magr == &youmonst));
	int newx = bhitpos.x + dx;
	int newy = bhitpos.y + dy;

	struct rm *room;
	boolean shopdoor = FALSE, shopwall = FALSE;
	
	//If we're out of bounds, return. Can happen if a bolt hits the level boundery.
	if(!isok(newx, newy))
		return;

	room = &levl[newx][newy];

	/* Projectile must be a digger */
	if (!((thrownobj->otyp == BLASTER_BOLT || thrownobj->otyp == HEAVY_BLASTER_BOLT || thrownobj->otyp == CARCOSAN_BOLT || thrownobj->otyp == LASER_BEAM)))
		return;

	/* Doors (but not artifact doors, and not barred doors -- those fall
	   through to the Iron Bars case below like plain bars would) */
	if (((closed_door(newx, newy) && !IS_BARS(newx, newy)) || room->typ == SDOOR) &&
		!artifact_door(newx, newy))
	{
		/* message */
		if (cansee(newx, newy)) (thrownobj->otyp == LASER_BEAM) ?
			pline("The %s cuts the door into chunks!", xname(thrownobj)) :
			pline("The door is blown to splinters by the impact!");
		/* check shops */
		if (*in_rooms(newx, newy, SHOPBASE)) {
			add_damage(newx, newy, (youagr ? 400L : 0L));
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, newx, newy, TRUE);
		/* create doorway */
		room->typ = DOOR;
		room->doormask = D_NODOOR;
		/* update vision */
		unblock_point(newx, newy);
		if (!Blind && cansee(newx, newy))
			newsym(newx, newy);
	}
	/* Walls (reduced chance for blasters) */
	else if (IS_WALL(room->typ) && may_dig(newx, newy) && (
		(thrownobj->otyp == LASER_BEAM) ||
		(thrownobj->otyp == BLASTER_BOLT && !rn2(20)) ||
		(thrownobj->otyp == CARCOSAN_BOLT && !rn2(20)) ||
		(thrownobj->otyp == HEAVY_BLASTER_BOLT && !rn2(5))
		)) {
		struct obj * otmp;	/* newly-created rocks */
		/* message */
		if (cansee(newx, newy)) (thrownobj->otyp == LASER_BEAM) ?
			pline("The %s cuts the wall into chunks!", xname(thrownobj)) :
			pline("The wall blows apart from the impact!");
		/* check shops */
		if (*in_rooms(newx, newy, SHOPBASE)) {
			add_damage(newx, newy, youagr ? 200L : 0L);
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, newx, newy, TRUE);
		/* create opening */
		if (level.flags.is_cavernous_lev && !in_town(newx, newy)) {
			room->typ = CORR;
		}
		else {
			room->typ = DOOR;
			room->doormask = D_NODOOR;
		}
		break_wall_trap(newx, newy);
		/* create rocks */
		otmp = mksobj_at(ROCK, newx, newy, NO_MKOBJ_FLAGS);
		otmp->quan = 20L + rnd(20);
		otmp->owt = weight(otmp);
		/* update vision */
		unblock_point(newx, newy);
		if (!Blind && cansee(newx, newy))
			newsym(newx, newy);
	}
	/* Rock (laser cutter only) */
	else if (isok(newx, newy) && (IS_ROCK(room->typ) && !IS_TREES(room->typ)) && may_dig(newx, newy) &&
		(thrownobj->otyp == LASER_BEAM)
		) {
		struct obj *otmp;	/* newly-created rocks */
		/* message */
		if (cansee(newx, newy))
			pline("The %s cuts the stone into chunks!", xname(thrownobj));
		/* check shops */
		if (*in_rooms(newx, newy, SHOPBASE)) {
			add_damage(newx, newy, youagr ? 200L : 0L);
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, newx, newy, TRUE);
		/* create opening */
		room->typ = CORR;
		/* create rocks */
		otmp = mksobj_at(ROCK, newx, newy, NO_MKOBJ_FLAGS);
		otmp->quan = 20L + rnd(20);
		otmp->owt = weight(otmp);
		/* update vision */
		unblock_point(newx, newy);
		if (!Blind && cansee(newx, newy))
			newsym(newx, newy);
	} else if (isok(newx, newy) && IS_TREES(room->typ) && may_dig(newx, newy) && (thrownobj->otyp == LASER_BEAM)) {
		int numsticks;
		struct obj *staff;
		/* message */
		if (cansee(newx, newy))
			pline("The %s cuts the %swood into chunks!", xname(thrownobj), IS_DEADTREE(room->typ) ? "petrified " : "");

		if (!(room->looted & TREE_LOOTED) && !rn2(5)){
			if(!In_neu(&u.uz) && u.uz.dnum != chaos_dnum && !Is_medusa_level(&u.uz) &&
					!(In_quest(&u.uz) && (Role_if(PM_NOBLEMAN) || Race_if(PM_DROW) ||
					(Race_if(PM_ELF) && (Role_if(PM_RANGER) || Role_if(PM_PRIEST) || Role_if(PM_NOBLEMAN) || Role_if(PM_WIZARD)))
					)) && u.uz.dnum != tower_dnum)
				(void) rnd_treefruit_at(newx, newy);
		}

		for(numsticks = d(2,4)-1; numsticks > 0; numsticks--){
			staff = mksobj_at(rn2(2) ? QUARTERSTAFF : CLUB, newx, newy, MKOBJ_NOINIT);
			if (IS_DEADTREE(room->typ)) set_material_gm(staff, MINERAL);
			else set_material_gm(staff, WOOD);
			staff->spe = 0;
			staff->cursed = staff->blessed = FALSE;
		}
		if(!flags.mon_moving && u.sealsActive&SEAL_EDEN) unbind(SEAL_EDEN,TRUE);

		room->typ = SOIL;
		unblock_point(newx, newy);
		if (!Blind && cansee(newx, newy))
			newsym(newx, newy);
	}
	/* Iron Bars, or a closed/locked barred door (laser cutter only) */
	else if (isok(newx, newy) && IS_BARS(newx, newy) &&
		(thrownobj->otyp == LASER_BEAM)
		) {
		int numbars;
		struct obj *otmp;
		boolean wasdoor = IS_DOOR(room->typ);
		/* message */
		if (cansee(newx, newy))
			pline("The %s cuts through the %s!", xname(thrownobj),
			      wasdoor ? "barred door" : "bars");
		/* create opening */
		room->typ = CORR;
		if (wasdoor)
			room->doormask = 0;
		/* create iron bars */
		for (numbars = d(2, 4) - 1; numbars > 0; numbars--){
			otmp = mksobj_at(BAR, newx, newy, MKOBJ_NOINIT);
			set_material_gm(otmp, IRON);
			otmp->spe = 0;
			otmp->cursed = otmp->blessed = FALSE;
		}
		/* update vision */
		if (!Blind && cansee(newx, newy))
			newsym(newx, newy);
	}

	/* if you damaged a shop, add to bill */
	if (youagr && (shopdoor || shopwall)) (thrownobj->otyp == LASER_BEAM) ?
		pay_for_damage("cut into", FALSE) :
		pay_for_damage("blast into", FALSE);

	return;
}

/*
 * do_digging_impact()
 *
 * Called when a digging-mpact weapon interacts with terrain by iron bars or some non-ZAP_POS.
 */
void
do_digging_impact(magr, weapon, x, y)
struct monst * magr;			/* Creature responsible for the projectile. Might not exist. */
struct obj * weapon;
int x;							/* */
int y;							/* */
{
	boolean youagr = (magr && (magr == &youmonst));
	struct rm *room = &levl[x][y];
	boolean shopdoor = FALSE, shopwall = FALSE;

	if(youagr && !couldsee(x,y))
		return;

	if(!youagr && !clear_path(x(magr), y(magr), x, y))
		return;

	/* Doors (but not artifact doors, and not barred doors -- those are
	   left untouched here, same as plain iron bars already are) */
	if (((closed_door(x, y) && !IS_BARS(x, y)) || room->typ == SDOOR) &&
		!artifact_door(x, y))
	{
		/* message */
		if (cansee(x, y))
			pline("The door crumbles!");
		/* check shops */
		if (*in_rooms(x, y, SHOPBASE)) {
			add_damage(x, y, (youagr ? 400L : 0L));
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, x, y, TRUE);
		/* create doorway */
		room->typ = DOOR;
		room->doormask = D_NODOOR;
		/* update vision */
		unblock_point(x, y);
		if (!Blind && cansee(x, y))
			newsym(x, y);
	}
	/* Walls */
	else if (IS_WALL(room->typ) && may_dig(x, y)) {
		struct obj * otmp;	/* newly-created rocks */
		/* message */
		if (cansee(x, y))
			pline("The wall crumbles!");
		/* check shops */
		if (*in_rooms(x, y, SHOPBASE)) {
			add_damage(x, y, youagr ? 200L : 0L);
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, x, y, TRUE);
		/* create opening */
		if (level.flags.is_cavernous_lev && !in_town(x, y)) {
			room->typ = CORR;
		}
		else {
			room->typ = DOOR;
			room->doormask = D_NODOOR;
		}
		break_wall_trap(x, y);
		/* create rocks */
		otmp = mksobj_at(ROCK, x, y, NO_MKOBJ_FLAGS);
		otmp->quan = 20L + rnd(20);
		otmp->owt = weight(otmp);
		/* update vision */
		unblock_point(x, y);
		if (!Blind && cansee(x, y))
			newsym(x, y);
	}
	/* Rock (laser cutter only) */
	else if (isok(x, y) && IS_ROCK(room->typ) && may_dig(x, y)) {
		struct obj *otmp;	/* newly-created rocks */
		/* message */
		if (cansee(x, y))
			pline("The stone crumbles!");
		/* check shops */
		if (*in_rooms(x, y, SHOPBASE)) {
			add_damage(x, y, youagr ? 200L : 0L);
			shopwall = TRUE;
		}
		/* anger watch */
		if (youagr)
			watch_dig((struct monst *)0, x, y, TRUE);
		/* create opening */
		room->typ = CORR;
		/* create rocks */
		otmp = mksobj_at(ROCK, x, y, NO_MKOBJ_FLAGS);
		otmp->quan = 20L + rnd(20);
		otmp->owt = weight(otmp);
		/* update vision */
		unblock_point(x, y);
		if (!Blind && cansee(x, y))
			newsym(x, y);
	}
	// /* Iron Bars (laser cutter only) */
	// else if (isok(x, y) && (room->typ == IRONBARS) && 
		// (thrownobj->otyp == LASER_BEAM)
		// ) {
		// int numbars;
		// struct obj *otmp;
		// /* message */
		// if (cansee(x, y))
			// pline("The %s cuts through the bars!", xname(thrownobj));
		// /* create opening */
		// room->typ = CORR;
		// /* create iron bars */
		// for (numbars = d(2, 4) - 1; numbars > 0; numbars--){
			// otmp = mksobj_at(BAR, x, y, MKOBJ_NOINIT);
			// set_material_gm(otmp, IRON);
			// otmp->spe = 0;
			// otmp->cursed = otmp->blessed = FALSE;
		// }
		// /* update vision */
		// if (!Blind && cansee(newx, newy))
			// newsym(newx, newy);
	// }

	/* if you damaged a shop, add to bill */
	if (youagr && (shopdoor || shopwall))
		pay_for_damage("blast into", FALSE);

	return;
}

/*
 * destroy_projectile()
 *
 * Call this when the projectile should immediately cease to exist. Possibly explosively.
 */
void
destroy_projectile(magr, thrownobj)
struct monst * magr;			/* Creature responsible for the projectile. Might not exist. */
struct obj * thrownobj;			/* Projectile object. Must be free. Will no longer exist after this function. */
{
	boolean youagr = (magr && (magr == &youmonst));

	switch (thrownobj->otyp)
	{
	case FRAG_GRENADE:
	case GAS_GRENADE:
		grenade_explode(thrownobj, bhitpos.x, bhitpos.y, youagr, 0);
		break;

	case ROCKET:
		if (cansee(bhitpos.x, bhitpos.y))
			pline("%s explodes in a ball of fire!", Doname2(thrownobj));
		else
			You_hear("an explosion");
		explode(bhitpos.x, bhitpos.y, AD_FIRE, WEAPON_CLASS,
			d(3, 8), EXPL_FIERY, 1);
		obfree(thrownobj, (struct obj *)0);
		break;

	case BLASTER_BOLT:
	case HEAVY_BLASTER_BOLT:
	case CARCOSAN_BOLT:
		explode(bhitpos.x, bhitpos.y, AD_PHYS, 0,
			(thrownobj->otyp == CARCOSAN_BOLT ? (d(4, 5))     : thrownobj->otyp == HEAVY_BLASTER_BOLT ? (d(3, 10))   : (d(3, 6))),
			(thrownobj->otyp == CARCOSAN_BOLT ? (EXPL_YELLOW) : thrownobj->otyp == HEAVY_BLASTER_BOLT ? (EXPL_FIERY) : (EXPL_RED)),
			1);
		obfree(thrownobj, (struct obj *)0);
		break;

	default:
		obfree(thrownobj, (struct obj *)0);
	}
	return;
}

/*
 * end_projectile()
 * 
 * The projectile may or may not have hit a monster, but it is ending.
 * If the projectile had hit a monster, that may have destroyed the projectile.
 * 
 * [magr] might not exist -- if it doesn't exist, we need to be careful what we call
 * [thrownobj] may have been destroyed already -- if so, we just return early, as there's nothing to do
 */
STATIC_OVL void
end_projectile(struct projectile_flight * pf)
{
	struct monst * magr = pf->magr;
	struct monst * mdef = pf->mdef;
	struct obj * thrownobj = pf->thrownobj;
	boolean fired = (pf->hmoncode & HMON_FIRED);
	boolean forcedestroy = pf->forcedestroy;
	boolean youagr = (magr && (magr == &youmonst));

	/* need to check that thrownobj hasn't been dealt with already */
	if (!thrownobj)
		return;

	/* projectiles that never survive being fired; their special effects are handled in destroy_projectile() */
	if (fired && (
		thrownobj->otyp == ROCKET ||
		thrownobj->otyp == BLASTER_BOLT ||
		thrownobj->otyp == HEAVY_BLASTER_BOLT ||
		thrownobj->otyp == CARCOSAN_BOLT ||
		(is_bullet(thrownobj) && thrownobj->otyp != BLOOD_SPEAR)
		))
	{
		destroy_projectile(magr, thrownobj);
		pf->thrownobj = NULL;
		return;
	}

	/* projectiles that should always be destroyed, regardless of fired or whether or not they hit a "soft" surface */
	if (forcedestroy ||
		thrownobj->otyp == LASER_BEAM ||
		thrownobj->otyp == ACID_VENOM ||
		thrownobj->otyp == BLINDING_VENOM ||
		thrownobj->otyp == CREAM_PIE ||
		thrownobj->otyp == EGG
		)
	{
		/* prefer to destroy via breaktest, if possible */
		if (breaktest(thrownobj)) {
			tmp_at(DISP_FLASH, obj_to_glyph(thrownobj));
			tmp_at(bhitpos.x, bhitpos.y);
			if (cansee(bhitpos.x, bhitpos.y))
				delay_output();
			tmp_at(DISP_END, 0);
			breakmsg(thrownobj, cansee(bhitpos.x, bhitpos.y));
			breakobj(thrownobj, bhitpos.x, bhitpos.y, youagr, TRUE);
		}
		else {
			destroy_projectile(magr, thrownobj);
		}
		pf->thrownobj = NULL;
		return;
	}

	/* if the player was swallowed before throwing the object, special handling */
	if (youagr && pf->u_was_swallowed) {
		if (u.uswallow) {
			/* you are still swallowed */
			pline("%s into %s %s.",
				Tobjnam(thrownobj, "vanish"), s_suffix(mon_nam(u.ustuck)),
				is_animal(u.ustuck->data) ? "entrails" : "currents");
			/* corpses are digested, other objects just stored */
			if (is_animal(u.ustuck->data) &&
				thrownobj->otyp == CORPSE) {
				obfree(thrownobj, 0);
				pf->thrownobj = NULL;
				return;
			}
			else {
				if (thrownobj != uball)
					mpickobj(u.ustuck, thrownobj);
				else {
					/* ball-related stuff */
					thrownobj->owornmask |= (pf->old_wep_mask&(W_CHAIN|W_BALL));
					drop_ball(u.ux, u.uy);
				}
				pf->thrownobj = NULL;
				return;
			}
		}
		else {
			/* the thing you threw freed you (probably by killing the swallower) */
			/* we still want to remove a corpse thrown into the swallower -- hopefully mdef hasn't been cleaned up yet,
			 * otherwise we'll need to save mdef's data or something */
			if (mdef && is_animal(mdef->data) &&
				thrownobj->otyp == CORPSE) {
				obfree(thrownobj, 0);
				pf->thrownobj = NULL;
				return;
			}
			/* else go through the rest of the function */
		}
		/* It may not be. Possibly as a result of the xhity rework? */
		if(thrownobj->where != OBJ_FREE)
			return;
	}

	/* fragile objects shatter */
	if (!IS_SOFT(levl[bhitpos.x][bhitpos.y].typ) &&
		breaktest(thrownobj)) {

		tmp_at(DISP_FLASH, obj_to_glyph(thrownobj));
		tmp_at(bhitpos.x, bhitpos.y);
		if (cansee(bhitpos.x, bhitpos.y))
			delay_output();

		/* Nudzirath effects */
		if (youagr && is_shatterable(thrownobj) && !thrownobj->oerodeproof && u.specialSealsActive&SEAL_NUDZIRATH) {
			nudzirath_shatter(thrownobj, bhitpos.x, bhitpos.y);
			pf->thrownobj = NULL;
		}

		tmp_at(DISP_END, 0);
		if (pf->thrownobj) {
			breakmsg(thrownobj, cansee(bhitpos.x, bhitpos.y));
			breakobj(thrownobj, bhitpos.x, bhitpos.y, youagr, TRUE);
			pf->thrownobj = NULL;
		}
		return;
	}

	/* do floor effects (like lava) -- if it returned true the item was destroyed */
	if (flooreffects(thrownobj, bhitpos.x, bhitpos.y, "fall")) {
		pf->thrownobj = NULL;
		return;
	}
	
	/* note that the item is no longer in anything's inventory */
	obj_no_longer_held(thrownobj);

	/* shopkeepers snatch up pickaxes */
	if (mdef && mdef->isshk && is_pick(thrownobj) && !DEADMONSTER(mdef)) {
		if (cansee(bhitpos.x, bhitpos.y))
			pline("%s snatches up %s.",
			Monnam(mdef), the(xname(thrownobj)));
		if (*u.ushops)
			check_shop_obj(thrownobj, bhitpos.x, bhitpos.y, FALSE);
		(void)mpickobj(mdef, thrownobj);	/* may merge and free obj */
		pf->thrownobj = NULL;
		return;
	}

	/* candles are snuffed */
	(void)snuff_candle(thrownobj);

	/* grenades are armed */
	if (is_grenade(thrownobj))
		arm_bomb(thrownobj, youagr);

	/* if there wasn't a creature at the projectile's hitspot, it might fall down the stairs */
	if (!mdef && ship_object(thrownobj, bhitpos.x, bhitpos.y, FALSE)) {
		pf->thrownobj = NULL;
		return;
	}

	/* now, place the object on the floor */
	place_object(thrownobj, bhitpos.x, bhitpos.y);

	/* possibly 'donate' it to a shop */
	if (youagr && *u.ushops && thrownobj != uball)
		check_shop_obj(thrownobj, bhitpos.x, bhitpos.y, FALSE);

	/* stack it */
	stackobj(thrownobj);

	/* ball-related stuff */
	if (thrownobj == uball) {
		thrownobj->owornmask |= (pf->old_wep_mask&(W_CHAIN|W_BALL));
		drop_ball(bhitpos.x, bhitpos.y);
	}

	/* update screen to see the new location of thrownobj */
	if (cansee(bhitpos.x, bhitpos.y))
		newsym(bhitpos.x, bhitpos.y);

	/* recalculate vision if we threw a lightsource */
	if (obj_sheds_light(thrownobj))
		vision_full_recalc = 1;

	/* damage the contents of a container */
	if (!IS_SOFT(levl[bhitpos.x][bhitpos.y].typ))
		container_impact_dmg(thrownobj);

	return;
}

/* Ends the flight of a projectile that has struck the floor at bhitpos. */
STATIC_OVL void
projectile_hits_floor(struct projectile_flight * pf)
{
	if (!pf->thrownobj)
		return;

	/* specific effects before end_projectile, if thrownobj still exists */
	if (pf->magr == &youmonst) {
		if (IS_ALTAR(levl[bhitpos.x][bhitpos.y].typ))
			doaltarobj(pf->thrownobj, god_at_altar(bhitpos.x,bhitpos.y));
		else
			pline("%s hit%s the %s.", Doname2(pf->thrownobj),
			(pf->thrownobj->quan == 1L) ? "s" : "", surface(bhitpos.x, bhitpos.y));
	}
	/* end projectile*/
	end_projectile(pf);
}

/* Drops *obj_p, a free object, onto the floor at bhitpos as if it were a projectile.
 * Sets *obj_p to NULL if it is destroyed. */
void
hitfloor2(struct monst * magr, struct obj ** obj_p, struct obj * launcher, boolean fired, boolean forcedestroy)
{
	struct projectile_flight pf;

	if (!(*obj_p))
		return;

	(void) memset((genericptr_t)&pf, 0, sizeof(struct projectile_flight));
	pf.magr = magr;
	pf.thrownobj = *obj_p;
	pf.launcher = launcher;
	pf.vpointer = launcher;
	pf.hmoncode = HMON_PROJECTILE|(fired ? HMON_FIRED : 0);
	pf.forcedestroy = forcedestroy ? TRUE : FALSE;
	pf.u_was_twoweap = u.twoweap ? TRUE : FALSE;
	pf.u_was_swallowed = u.uswallow ? TRUE : FALSE;
	pf.old_wep_mask = (*obj_p)->owornmask;

	projectile_hits_floor(&pf);
	*obj_p = pf.thrownobj;
}


/* 
 * projectile_attack()
 * 
 * A projectile is going towards mdef
 * 
 * This should end the projectile unless MM_MISS is returned.
 *  
 */
STATIC_OVL int
projectile_attack(struct projectile_flight * pf)
{
	struct monst * magr = pf->magr;
	struct monst * mdef = pf->mdef;
	struct obj * thrownobj = pf->thrownobj;
	struct obj * launcher = pf->launcher;
	struct trap * trap = pf->trap;
	void * vpointer = pf->vpointer;
	int hmoncode = pf->hmoncode;
	int range	= pf->range;
	int range2	= pf->initrange;
	boolean forcedestroy = pf->forcedestroy;
	boolean youagr = (magr == &youmonst);
	boolean youdef = (mdef == &youmonst);
	struct permonst * pa = magr ? (youagr ? youracedata : magr->data) : (struct permonst *)0;
	struct permonst * pd = youdef ? youracedata : mdef->data;

	boolean fired = (hmoncode & HMON_FIRED);

	int result;
	int accuracy;
	int dieroll;
	int vis = 0;

	/* Set up the visibility of action */
	if (youagr || youdef || ((!magr || cansee(x(magr), y(magr))) && cansee(x(mdef), y(mdef))))
	{
		if (youagr || (magr && cansee(x(magr), y(magr)) && canseemon(magr)) || (trap && cansee(trap->tx, trap->ty)))
			vis |= VIS_MAGR;
		if (youdef || (cansee(x(mdef), y(mdef)) && canseemon(mdef)))
			vis |= VIS_MDEF;
		if (youagr || youdef || (magr && canspotmon(magr)) || canspotmon(mdef))
			vis |= VIS_NONE;
	}

	boolean blaster_proj = (thrownobj->otyp == LASER_BEAM || thrownobj->otyp == BLASTER_BOLT
		|| thrownobj->otyp == HEAVY_BLASTER_BOLT || thrownobj->otyp == CARCOSAN_BOLT);
	int mon_deflect_skill = youdef ? 0 : (pd->mflagsf&MF_MARTIAL_E) ? P_EXPERT : (pd->mflagsf&MF_MARTIAL_S) ? P_SKILLED : P_BASIC;

	/* train player's Shien skill, if player is defending */
	if (youdef && uwep && is_lightsaber(uwep) && litsaber(uwep) && P_SKILL(weapon_type(uwep)) >= P_BASIC){
		if (P_SKILL(P_SHII_CHO) >= P_BASIC){
			if (activeFightingForm(FFORM_SHII_CHO) ||activeFightingForm(FFORM_SHIEN))
				use_skill(P_SHIEN, 1);
		}
	}

	/* sometimes projectiles have an early return */
	/* you can catch your own boomerangs */
	if (youdef && youagr && is_boomerang(thrownobj)) {
		if (!(Fumbling || (!thrownobj->oartifact && rn2(18) >= ACURR(A_DEX)))) {
			/* we catch it */
			You("skillfully catch %s.", the(xname(thrownobj)));
			exercise(A_DEX, TRUE);
			return_thrownobj(pf);
			pf->thrownobj = NULL;
			return MM_HIT;
		}
		/* else do the rest of the function, ouch! */
	}
	/* Sansara Mirror */
	if (rn2(2) && (
		(youdef && (
		(uwep && uwep->oartifact == ART_SANSARA_MIRROR) || (uswapwep && uswapwep->oartifact == ART_SANSARA_MIRROR)
		))
		||
		(!youdef && (
		(MON_WEP(mdef) && MON_WEP(mdef)->oartifact == ART_SANSARA_MIRROR) || (MON_SWEP(mdef) && MON_SWEP(mdef)->oartifact == ART_SANSARA_MIRROR)
		))
		))
	{
		/* message */
		if (vis) {
			pline("Sansara twists and reflects.");
		}
		/* return to sender */
		pf->dx *= -1;
		pf->dy *= -1;
		/* spends some range */
		if (range2 > range) {
			pf->range = pf->initrange;
			pf->initrange -= range2 - range;
		}
		return MM_REFLECT;
	}
	/* blaster bolts and laser beams are reflected by regular reflection */
	else if ((thrownobj->otyp == LASER_BEAM || thrownobj->otyp == BLASTER_BOLT || thrownobj->otyp == HEAVY_BLASTER_BOLT || thrownobj->otyp == CARCOSAN_BOLT)
		&& (youdef ? Reflecting : mon_reflects(mdef, (char *)0)))
	{
		boolean shienuse = FALSE;
		/* if the player is using Shien lightsaber form, they can direct the reflection */
		if (youdef && uwep && is_lightsaber(uwep) && litsaber(uwep)
			&& activeFightingForm(FFORM_SHIEN) && (!uarm || is_light_armor(uarm))
			&& rnd(3) < FightingFormSkillLevel(FFORM_SHIEN)
		){
			You("reflect the %s with your lightsaber!", doname(thrownobj));
			if (getdir("Redirect it which way?"))
				shienuse = TRUE;
		}
		if (youdef && shienuse && (u.dx || u.dy)) {
			pf->dx = u.dx;
			pf->dy = u.dy;
		}
		else if (youdef || !has_template(mdef, FRACTURED)){
			pf->dx *= -1;
			pf->dy *= -1;
		}
		else {
			int i = rn2(8);
			pf->dx = xdir[i];
			pf->dy = ydir[i];
		}
		/* spends some range */
		if (range2 > range) {
			pf->range = pf->initrange;
			pf->initrange -= range2 - range;
		}
		return MM_REFLECT;
	}
	/* Non-future (and rockets) protectiles are blown back by Tiamat's winds (somehow!) */
	/*  And also not a rock from a sling. It's pretty arbitrary, but the idea is aerodynamic stuff gets blown back. */
	else if (aerodynamic_projectile(thrownobj, launcher)
		&& !trap
		&& (mdef->mtyp == PM_TIAMAT__THE_FIEND_OF_WIND || (mdef->mtyp == PM_CHAOS && !PURIFIED_WIND)))
	{
		pf->dx *= -1;
		pf->dy *= -1;
		pline("%s path is curved by the wind!", s_suffix(The(xname(thrownobj))));
		/* spends some range */
		if (range2 > range) {
			pf->range = pf->initrange;
			pf->initrange -= range2 - range;
		}
		return MM_REFLECT;
	}
	/* a Whirling Sword with the no-arrow upgrade burns projectiles (not blaster bolts or laser beams) aimed at its wielder out of the air */
	else if (!blaster_proj
		&& (artinstance[ART_WHIRLING_SWORD].WSwordUpgrades&WSPROP_NOARROW)
		&& (youdef ? (uwep && uwep->oartifact == ART_WHIRLING_SWORD) : (MON_WEP(mdef) && MON_WEP(mdef)->oartifact == ART_WHIRLING_SWORD))
	){
		if (youdef)
			pline("%s burns %s out of the %s!", Yname2(uwep), doname(thrownobj), (Underwater || Is_waterlevel(&u.uz)) ? "water" : "air");
		else if (vis&VIS_MDEF)
			pline("%s %s burns %s out of the %s!", s_suffix(Monnam(mdef)), xname(MON_WEP(mdef)), doname(thrownobj), (Underwater || Is_waterlevel(&u.uz)) ? "water" : "air");
		obfree(thrownobj, (struct obj*) 0);
		pf->thrownobj = NULL;
		return MM_HIT;
	}
	/* the player has a chance to burn some projectiles (not blaster bolts or laser beams) out of the air with a lightsaber */
	else if (!(thrownobj->otyp == LASER_BEAM || thrownobj->otyp == BLASTER_BOLT || thrownobj->otyp == HEAVY_BLASTER_BOLT || thrownobj->otyp == CARCOSAN_BOLT)
		&& youdef && uwep && is_lightsaber(uwep) && litsaber(uwep) && (
			(activeFightingForm(FFORM_SHIEN) && rnd(3) < FightingFormSkillLevel(FFORM_SHIEN)) ||
			(activeFightingForm(FFORM_SORESU) && rnd(3) < FightingFormSkillLevel(FFORM_SORESU))
		)
	){
		You("burn %s out of the %s!", doname(thrownobj), (Underwater || Is_waterlevel(&u.uz)) ? "water" : "air");
		obfree(thrownobj, (struct obj*) 0);
		pf->thrownobj = NULL;
		return MM_HIT;
	}
	/* the hero's deflect grace lets the hero redirect projectiles in any direction; intelligent pets always throw them back at the attacker */
	else if (!blaster_proj && !is_bullet(thrownobj) && !youagr && grace_active(AAT_GRACE_DEFLECT, mdef, (struct obj *)0, 0, GRACE_STRONG, (int *)0)
		&& (youdef ? rnd(3) < P_SKILL(P_BARE_HANDED_COMBAT)
			: (magr && !magr->mtame && intelligent_mon(mdef) && rnd(3) < mon_deflect_skill))
	){
		boolean redirected = FALSE;
		if (youdef) {
			You("redirect %s!", the(xname(thrownobj)));
			if (getdir("Redirect it which way?") && (u.dx || u.dy)) {
				pf->dx = u.dx;
				pf->dy = u.dy;
				redirected = TRUE;
			}
		}
		else if (vis) {
			pline("%s redirects %s!", Monnam(mdef), the(xname(thrownobj)));
		}
		if (!redirected) {
			pf->dx *= -1;
			pf->dy *= -1;
		}
		/* spends some range */
		if (range2 > range) {
			pf->range = pf->initrange;
			pf->initrange -= range2 - range;
		}
		/* zero-range projectiles (from traps) have no range to spend, so give a redirected one a fresh flight */
		else if (range2 == 0 && (pf->dx || pf->dy)) {
			pf->range = pf->initrange = BOLT_LIM;
		}
		return MM_REFLECT;
	}
	/* dust mantles blow aerodynamic projectiles back at whoever launched them */
	else if (aerodynamic_projectile(thrownobj, launcher) && !trap && !(youagr && youdef)
		&& mon_has_mantle(mdef, AD_BLND)
	){
		if (vis)
			pline("%s blown back by %s dust mantle!", Tobjnam(thrownobj, "are"),
				youdef ? "your" : s_suffix(mon_nam(mdef)));
		pf->dx *= -1;
		pf->dy *= -1;
		/* spends some range */
		if (range2 > range) {
			pf->range = pf->initrange;
			pf->initrange -= range2 - range;
		}
		return MM_REFLECT;
	}
	/* the deflect grace also lets the hero and intelligent pets block projectiles that weren't redirected */
	else if (!blaster_proj && !youagr && !(magr && magr->mtame && !youdef) && grace_active(AAT_GRACE_DEFLECT, mdef, youdef ? uwep : MON_WEP(mdef), 0, GRACE_WEAK, (int *)0)
		&& (youdef ? rnd(3) < P_SKILL(weapon_type(uwep))
			: (intelligent_mon(mdef) && rnd(3) < mon_deflect_skill))
	){
		if (youdef)
			You("deflect %s!", the(xname(thrownobj)));
		else if (vis)
			pline("%s deflects %s!", Monnam(mdef), the(xname(thrownobj)));
		pf->range = pf->initrange = 0;
		return MM_MISS;
	}

	/* unicorns */
	if (thrownobj->oclass == GEM_CLASS && is_unicorn(pd) && !forcedestroy) {
		if (youdef)
		{
			if (thrownobj->otyp > LAST_GEM) {
				You("catch the %s.", xname(thrownobj));
				You("are not interested in %s junk.",
					(magr ? s_suffix(mon_nam(magr)) : "that"));
				makeknown(thrownobj->otyp);
				dropy(thrownobj);
			}
			else {
				You("accept %s gift in the spirit in which it was intended.",
					(magr ? s_suffix(mon_nam(magr)) : "the mysterious"));
				(void)hold_another_object(thrownobj,
					"You catch, but drop, %s.", xname(thrownobj),
					"You catch:");
			}
			pf->thrownobj = NULL;
			return MM_HIT;
		}
		else if(youagr)
		{
			if (vis && mdef->mtame) {
				pline("%s catches and drops %s.", Monnam(mdef), the(xname(thrownobj)));
			}
			else {
				if (thrownobj->oartifact && vis){ //All gem artifacts need to force a "the" here.
					pline("%s catches the %s.", Monnam(mdef), xname(thrownobj));
				}
				else if (vis) {
					pline("%s catches %s.", Monnam(mdef), the(xname(thrownobj)));
				}
				if (gem_accept(mdef, thrownobj)) {
					pf->thrownobj = NULL;
					return MM_HIT;
				}
					
			}
			/* not accepted -- drop it there */
			pf->range = pf->initrange = 0;
			return MM_MISS;
		}
		/* mvm unicorn gem throw-catch is not a thing. */
	}

	/* quest leader */
	if (youagr && quest_arti_hits_leader(thrownobj, mdef)) {
		/* not wakeup(), which angers non-tame monsters */
		mdef->msleeping = 0;
		mdef->mstrategy &= ~STRAT_WAITMASK;
		if (mdef->mcanmove) {
			quest_art_swap(&pf->thrownobj, mdef);
			pf->thrownobj = NULL;
			return MM_HIT;
		}
		else {
			/* drop it there */
			pf->range = pf->initrange = 0;
			return MM_MISS;
		}
	}

	/* you throwing to a pet */
	if (youagr && mdef->mtame && !forcedestroy && thrownobj != uball) {
		if (mdef->mcanmove &&
			(!is_animal(mdef->data)) &&
			(!mindless_mon(mdef) || (mdef->mtyp == PM_CROW_WINGED_HALF_DRAGON && thrownobj->oartifact == ART_YORSHKA_S_SPEAR)) &&
			!launcher
			) {
			if (vis) {
				pline("%s catches %s.", Monnam(mdef), the(xname(thrownobj)));
			}
			obj_extract_self(thrownobj);
			(void)mpickobj(mdef, thrownobj);
			if ((mon_attacktype(mdef, AT_WEAP) ||
				mon_attacktype(mdef, AT_DEVA) ||
				mon_attacktype(mdef, AT_JUGL) ||
				mon_attacktype(mdef, AT_XWEP)
				) &&
				mdef->weapon_check == NEED_WEAPON) {
				mdef->weapon_check = NEED_HTH_WEAPON;
				(void)mon_wield_item(mdef);
			}
			m_dowear(mdef, FALSE);
			newsym(x(mdef), y(mdef));
			pf->thrownobj = NULL;
			return MM_HIT;
		}
	}

	/* feeding domestic animals */
	if ((befriend_with_obj(mdef->data, thrownobj) || (mdef->mtame && dogfood(mdef, thrownobj) <= 2))	/* 2 <=> ACCFOOD */
		&& !forcedestroy) {
		if (tamedog(mdef, thrownobj))
		{
			pf->thrownobj = NULL;
			return MM_HIT;           	/* obj is gone */
		}
		else {
			/* not tmiss(), which angers non-tame monsters */
			miss(xname(thrownobj), mdef);
			mdef->msleeping = 0;
			mdef->mstrategy &= ~STRAT_WAITMASK;
			return MM_MISS;
		}
	}
	/* gold -- youdef is you throwing gold upwards and it falling back down */
	if (!youdef && thrownobj->oclass == COIN_CLASS && !(youagr && u.uswallow))
	{
		if(ghitm(mdef, thrownobj))
			pf->thrownobj = NULL;
		return MM_HIT;
	}

	if (youdef && Invulnerable) {
		You("are unharmed by %s.", the(mshot_xname(thrownobj)));
		stop_occupation();
		return MM_MISS;
	}

	/* Determine if the projectile hits */
	dieroll = rnd(20);
	struct attack dummy = { AT_WEAP, AD_PHYS, 0, 0, .bodypart = ATKBP(NONE) };
	struct attack * attkp = &dummy;
	int shield_margin = -1;
	if (magr && attacktype_fordmg(magr->data, AT_WEAP, AD_PHYS))
		attkp = attacktype_fordmg(magr->data, AT_WEAP, AD_PHYS);

	accuracy = tohitval(magr, mdef, attkp, thrownobj, vpointer, hmoncode, 0, &shield_margin);

	if (miss_via_insubstantial(magr, mdef, attkp, thrownobj, vis)) {
		/* message already printed by miss_via_insubstantial */;
	}
	else if (!shield_aura_deflects(mdef) && !grace_dodges(mdef) && (accuracy > dieroll || (dieroll == 1 && accuracy > -10)))
	{
		/* a mantle may stop the projectile before it lands */
		if (mantle_stops_blow(magr, mdef, &pf->thrownobj, vis, (boolean *)0))
			return MM_MISS;
		/* hit */
		/* (player-only) exercise dex */
		if (youagr)
			exercise(A_DEX, TRUE);
		/* (monster-only) calculate monster bonus damage */
		int dmg = (attkp != &dummy) ? d(attkp->damn, attkp->damd) : 0;
		/* call hmon to make the projectile hit */
		/* hmon will do hitmsg */
		result = hmon_general(magr, mdef, attkp, attkp, &pf->thrownobj, vpointer, hmoncode, 0, dmg, TRUE, dieroll, FALSE, vis);
		thrownobj = pf->thrownobj;
		/* wake up defender */
		wakeup2(mdef, youagr);

		/* anger shopkeep */
		if (youagr && mdef && mdef->isshk &&
			(!inside_shop(u.ux, u.uy) ||
			!index(in_rooms(mdef->mx, mdef->my, SHOPBASE), *u.ushops)))
			hot_pursuit(mdef);

		/* deal with projectile */
		if (!thrownobj) {
			/*hmon destroyed it, we're already done*/;
		}
		/* special-case for Center of All -- sometimes its projectiles get added to your inventory */
		else if (*hp(mdef)>0 && youdef && magr && magr->mtyp == PM_CENTER_OF_ALL && thrownobj->otyp == LOADSTONE && !rn2(3))
		{
			pickup_object(thrownobj, 1, TRUE);
			pf->thrownobj = NULL;
			result |= MM_HIT;
		}
		else if(!(youdef ? u.uentangled_oid : (mdef->entangled_oid || DEADMONSTER(mdef))) && (thrownobj->otyp == ROPE_OF_ENTANGLING || thrownobj->otyp == BANDS || thrownobj->otyp == RAZOR_WIRE)){
			if(youdef){
				u.uentangled_oid = thrownobj->o_id;
				u.uentangled_otyp = thrownobj->otyp;
			}
			else {
				mdef->entangled_otyp = thrownobj->otyp;
				mdef->entangled_oid = thrownobj->o_id;
				mdef->movement = 0;
			}

			if(youdef)
				pickup_object(thrownobj, 1, TRUE);
			else
				mpickobj(mdef, thrownobj);
			pf->thrownobj = NULL;
			result |= MM_HIT;
		}
		/* general case */
		else {
			/* projectiles other than magic stones
			 * sometimes disappear when thrown
			 * WAC - Spoon always disappears after doing damage
			 */
			boolean broken = FALSE;

			/* forcedestroy -- caller says to destroy the projectile */
			if (forcedestroy) {
				broken = TRUE;
			}
			/* artifacts and oproped items survive */
			else if ((thrownobj->oartifact || !check_oprop(thrownobj, OPROP_NONE)) && thrownobj->oartifact != ART_HOUCHOU) {
				broken = FALSE;
			}
			/* specific item types that always break, or are forced to break by being artifactness */
			else if (
				(launcher && fired && (launcher->oartifact == ART_HELLFIRE || launcher->oartifact == ART_BOW_OF_SKADI)) ||
				(thrownobj->oartifact == ART_HOUCHOU) ||
				(fired && thrownobj->otyp == BULLET) || 
				(fired && thrownobj->otyp == SILVER_BULLET) || 
				(fired && thrownobj->otyp == BLOOD_BULLET) || 
				(fired && thrownobj->otyp == SHOTGUN_SHELL) || 
				(fired && thrownobj->otyp == ROCKET) || 
				(fired && thrownobj->otyp == BLASTER_BOLT) ||
				(fired && thrownobj->otyp == HEAVY_BLASTER_BOLT) ||
				(fired && thrownobj->otyp == CARCOSAN_BOLT) ||
				(fired && thrownobj->otyp == FRAG_GRENADE) || 
				(fired && thrownobj->otyp == GAS_GRENADE))
				{
				broken = TRUE;
			}
			/* general item mulching */
			else if ((objects[thrownobj->otyp].oc_skill < P_NONE &&
				objects[thrownobj->otyp].oc_skill > -P_BOOMERANG &&
				thrownobj->oclass != GEM_CLASS &&
				thrownobj->otyp != SHURIKEN &&
				!objects[thrownobj->otyp].oc_magic)
			) {
				/* mulch code */
				/* we were breaking 2/3 of everything unconditionally.
				* we still don't want anything to survive unconditionally,
				* but we need ammo to stay around longer on average.
				*/
				int break_chance = 3 + greatest_erosion(thrownobj) - thrownobj->spe - ((launcher && launcher->oartifact == ART_UNSTOPPABLE) ? 3 : 0);
				if (break_chance > 1)
					broken = rn2(break_chance);
				else
					broken = !rn2(4 - break_chance);
				if (thrownobj->blessed && rnl(100) < 25)
					broken = FALSE;
			}
			/* handle breakage */
			if (broken) {
				if (*u.ushops) {
					check_shop_obj(thrownobj, bhitpos.x, bhitpos.y, TRUE);
				}
				//#ifdef FIREARMS
				destroy_projectile(magr, thrownobj);
				pf->thrownobj = NULL;

				/* check if explosions changed result */
				if (*hp(mdef) <= 0)
					result |= MM_DEF_DIED;
			}
			else {
				/* possibly damage the projectile -- at this point it is surviving */
				passive_obj2(magr, mdef, thrownobj, (struct attack *)0, (struct attack *)0);
			}
		}
		return result;
	}
	else
	{
		/* miss */
		/* train player's Shield skill if applicable */
		if (youdef && shield_margin > 0 && (dieroll-accuracy <= shield_margin))
			use_skill(P_SHIELD, 1);
		/* print missmsg */
		if (vis) {
			if (youdef) {
				if (Blind)
					pline("%s %s.", (The(mshot_xname(thrownobj))), (vtense(mshot_xname(thrownobj), "miss")));
				else
					pline("It misses.");
			}
			else {
				if (!canseemon(mdef) || (mdef->m_ap_type && mdef->m_ap_type != M_AP_MONSTER)) {
					/* If the target can't be seen or doesn't look like a valid target,
					* avoid "the arrow misses it," or worse, "the arrows misses the mimic."
					* An attentive player will still notice that this is different from
					* an arrow just landing short of any target (no message in that case),
					* so will realize that there is a valid target here anyway.
					*/
					pline("%s %s.", (The(mshot_xname(thrownobj))), (vtense(mshot_xname(thrownobj), "miss")));
				}
				else if (trap) {
					/* Traps are surprises! */
					/* Grammatically, it assumes that the projectile has not been stated already.
					   (NOT: A dart shoots out! Foo is missed by a dart!) */
					pline("%s is %s by %s!",
						Monnam(mdef),
						((dieroll - accuracy) < 3 ? "almost hit" : "missed"),
						an(mshot_xname(thrownobj))
						);
				}
				else {
					pline("%s %s %s.",
						(The(mshot_xname(thrownobj))),
						(vtense(mshot_xname(thrownobj), "miss")),
						(((cansee(bhitpos.x, bhitpos.y) || canspotmon(mdef)) && flags.verbose) ? mon_nam(mdef) : "it")
						);
				}
			}
		}
		/* possibly wake defender */
		if (youdef || (!mdef->msleeping && mdef->mcanmove))
		{
			wakeup2(mdef, youagr);
		}
		/* anger shopkeep */
		if (youagr && mdef && mdef->isshk &&
			(!inside_shop(u.ux, u.uy) ||
			!index(in_rooms(mdef->mx, mdef->my, SHOPBASE), *u.ushops)))
			hot_pursuit(mdef);
		return MM_MISS;
	}

	return MM_MISS;
}

void
quest_art_swap(obj_p, mon)
struct obj ** obj_p;
struct monst * mon;
{
	struct obj * obj = *obj_p;
	/* don't make game unwinnable if naive player throws artifact
	at leader.... */
	pline("%s catches %s.", Monnam(mon), the(xname(obj)));
	if (mon->mpeaceful) {
		if (Race_if(PM_ELF) && mon->mtyp == PM_CELEBORN){
			boolean next2u = monnear(mon, u.ux, u.uy);
			if (obj->oartifact == ART_PALANTIR_OF_WESTERNESSE &&
				yn("If you prefer, we can use the Palantir to secure the city, and you can use my bow in your travels.") == 'y'
				){
				obfree(obj, (struct obj *)0);
				*obj_p = NULL;
				obj = mksobj(ELVEN_BOW, NO_MKOBJ_FLAGS);
				obj = oname(obj, artiname(ART_BELTHRONDING));
				obj->oerodeproof = TRUE;
				obj->blessed = TRUE;
				obj->cursed = FALSE;
				obj->spe = rn2(8);
				pline("%s %s %s to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* into your inventory */
				(void)encumber_msg();
			}
			else {
				pline("%s %s %s back to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* back into your inventory */
				(void)encumber_msg();
			}
		}
		else if (Race_if(PM_DROW)){
			boolean next2u = monnear(mon, u.ux, u.uy);
			if (quest_status.got_thanks) finish_quest(obj);
			if (obj->oartifact == ART_SILVER_STARLIGHT && quest_status.got_thanks && mon->mtyp == PM_ECLAVDRA &&
				yn("Do you wish to take the Wrathful Spider, instead of this?") == 'y'
				){
				obfree(obj, (struct obj *)0);
				*obj_p = NULL;
				obj = mksobj(DROVEN_CROSSBOW, NO_MKOBJ_FLAGS);
				obj = oname(obj, artiname(ART_WRATHFUL_SPIDER));
				obj->oerodeproof = TRUE;
				obj->blessed = TRUE;
				obj->cursed = FALSE;
				obj->spe = rn2(8);
				finish_quest(obj);
				pline("%s %s %s to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* into your inventory */
				(void)encumber_msg();
			}
			else if (obj->oartifact == ART_TENTACLE_ROD && quest_status.got_thanks && mon->mtyp == PM_SEYLL_AUZKOVYN &&
				yn("Do you wish to take the Crescent Blade, instead of this?") == 'y'
				){
				obfree(obj, (struct obj *)0);
				*obj_p = NULL;
				obj = mksobj(SABER, NO_MKOBJ_FLAGS);
				obj = oname(obj, artiname(ART_CRESCENT_BLADE));
				obj->oerodeproof = TRUE;
				obj->blessed = TRUE;
				obj->cursed = FALSE;
				obj->spe = rnd(7);
				finish_quest(obj);
				pline("%s %s %s to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* into your inventory */
				(void)encumber_msg();
			}
			else if (obj->oartifact == ART_DARKWEAVER_S_CLOAK && quest_status.got_thanks && mon->mtyp == PM_ECLAVDRA &&
				yn("Do you wish to take Spidersilk, instead of this?") == 'y'
				){
				obfree(obj, (struct obj *)0);
				*obj_p = NULL;
				obj = mksobj(DROVEN_CHAIN_MAIL, NO_MKOBJ_FLAGS);
				obj = oname(obj, artiname(ART_SPIDERSILK));
				obj->oerodeproof = TRUE;
				obj->blessed = TRUE;
				obj->cursed = FALSE;
				obj->spe = rn2(8);
				finish_quest(obj);
				pline("%s %s %s to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* into your inventory */
				(void)encumber_msg();
			}
			else if (obj->oartifact == ART_TENTACLE_ROD && quest_status.got_thanks && mon->mtyp == PM_DARUTH_XAXOX &&
				yn("Do you wish to take the Webweaver's Crook, instead of this?") == 'y'
				){
				obfree(obj, (struct obj *)0);
				*obj_p = NULL;
				obj = mksobj(FAUCHARD, NO_MKOBJ_FLAGS);
				obj = oname(obj, artiname(ART_WEBWEAVER_S_CROOK));
				obj->oerodeproof = TRUE;
				obj->blessed = TRUE;
				obj->cursed = FALSE;
				obj->spe = rnd(3) + rnd(4);
				finish_quest(obj);
				pline("%s %s %s to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* into your inventory */
				(void)encumber_msg();
			}
			else {
				if (!quest_status.got_thanks) finish_quest(obj);	/* acknowledge quest completion */
				pline("%s %s %s back to you.", Monnam(mon),
					(next2u ? "hands" : "tosses"), the(xname(obj)));
				if (!next2u) sho_obj_return(obj, u.ux, u.uy);
				obj = addinv(obj);	/* back into your inventory */
				(void)encumber_msg();
			}
		}
		else {
			boolean next2u = monnear(mon, u.ux, u.uy);

			finish_quest(obj);	/* acknowledge quest completion */
			pline("%s %s %s back to you.", Monnam(mon),
				(next2u ? "hands" : "tosses"), the(xname(obj)));
			if (!next2u) sho_obj_return(obj, u.ux, u.uy);
			obj = addinv(obj);	/* back into your inventory */
			(void)encumber_msg();
			if(Role_if(PM_MADMAN) && mon->mtyp == PM_CASSILDA_THE_IRON_MAIDEN){
				monvanished(mon);
			}
		}
	}
	else {
		/* angry leader caught it and isn't returning it */
		(void)mpickobj(mon, obj);
	}
	return;
}

/* show the currently thrown object returning to (destx, desty) in a straight line (not for boomerangs) */
void
sho_obj_return(thrownobj, destx, desty)
struct obj * thrownobj;
int destx;
int desty;
{
	int dx = destx - bhitpos.x;
	int dy = desty - bhitpos.y;

	/* check that it is okay to reduce dx and dy to small increments */
	if (dx && dy && (abs(dx) != abs(dy))) {
		return;
	}

	/* preference: don't show straight-line return for boomerangs */
	if (is_boomerang(thrownobj)) {
		return;
	}

	/* change dx and dy to be small increments */
	dx = sgn(dx);
	dy = sgn(dy);

	/* might already be our location (bounced off a wall) */
	if (bhitpos.x != destx || bhitpos.y != desty) {
		int x = bhitpos.x;
		int y = bhitpos.y;

		/* show its return */
		tmp_at(DISP_FLASH, obj_to_glyph(thrownobj));

		while (x != destx || y != desty) {
			tmp_at(x, y);
			if (cansee(x, y)) delay_output();
			x += dx;
			y += dy;
		}
		tmp_at(DISP_END, 0);
	}
	return;
}

/* 
 * return_thrownobj()
 * 
 * returns a projectile to its thrower, in the slot it was thrown from
 */
STATIC_OVL void
return_thrownobj(struct projectile_flight * pf)
{
	struct monst * magr = pf->magr;
	struct obj * thrownobj = pf->thrownobj;
	boolean youagr = (magr == &youmonst);
	struct obj * obj;

	/* check that thrownobj isn't already back in magr's possession */
	if (thrownobj->where != OBJ_FREE) {
		if (youagr && thrownobj->where == OBJ_INVENT)
			return;
		else if (!youagr && thrownobj->where == OBJ_MINVENT && thrownobj->ocarry == magr)
			return;
		else {
			impossible("thrownobj not free when returning?");
			return;
		}
	}

	if (youagr) {
		obj = addinv(thrownobj);
		(void)encumber_msg();
		if (obj->owornmask != pf->old_wep_mask) {
			rewield(obj, pf->old_wep_mask);
			u.twoweap = pf->u_was_twoweap;
		}
	}
	else {
		/* if it merged into another stack, it no longer exists */
		if (mpickobj(magr, thrownobj))
			return;
		if ((pf->old_wep_mask&W_WEP) && !MON_WEP(magr))
			setmwielded(magr, thrownobj, W_WEP);
		else if ((pf->old_wep_mask&W_SWAPWEP) && !MON_SWEP(magr))
			setmwielded(magr, thrownobj, W_SWAPWEP);
	}
}

/*
 * toss_up()
 * 
 * Hero tosses an object upwards with appropriate consequences.
 */
STATIC_OVL void
toss_up(obj, forcedestroy)
struct obj *obj;
boolean forcedestroy;
{
	char buf[BUFSZ];
	/* note: obj->quan == 1 */

	if (In_outdoors(&u.uz)) {
		Sprintf(buf, "flies upwards");
	}
	else {
		if (rn2(5)) {
			if (breaktest(obj)) {
				pline("%s hits the %s.", Doname2(obj), ceiling(u.ux, u.uy));
				breakmsg(obj, !Blind);
				breakobj(obj, u.ux, u.uy, TRUE, TRUE);
				return;
			}
			Sprintf(buf, "hits the %s", ceiling(u.ux, u.uy));
		}
		else {
			Sprintf(buf, "almost hits the %s", ceiling(u.ux, u.uy));
		}
	}
	if (insubstantial(youracedata) && !hits_insubstantial((struct monst *)0, &youmonst, (struct attack *)0, obj)) {
		pline("%s %s, then falls back down through you.", Doname2(obj), buf);
		hitfloor2(&youmonst, &obj, (struct obj *)0, FALSE, FALSE);
	}
	else {
		pline("%s %s, then falls back down towards your %s.",
			Doname2(obj), buf, body_part(HEAD));

		/* object now hits you */
		projectile((struct monst *)0, obj, (void *)0, HMON_PROJECTILE, u.ux, u.uy, 0, 0, 0, 0, forcedestroy, FALSE, FALSE);
		return;
	}
}

/*
 * calc_multishot()
 *
 * Calculates the multishot to use
 *
 * Assumes launcher is an appropriate launcher of ammo
 */
int
calc_multishot(struct monst *magr, struct obj *ammo, struct obj *launcher, int shotlimit)
{
	boolean youagr = (magr == &youmonst);
	int multishot = 1;
	int minmulti = 1;
	int skill;
	
	if (launcher && !(launcher->oartifact == ART_PEN_OF_THE_VOID))
		skill = objects[launcher->otyp].oc_skill;
	else
		skill = abs(objects[ammo->otyp].oc_skill);

	if (youagr ? (Confusion || Stunned) : (magr->mconf))
	{
		/* no skill bonuses to multishot when confused */
		multishot = 1;
	}
	else if (
		(ammo_and_launcher(ammo, launcher) && skill != P_CROSSBOW) ||
		(skill == P_DAGGER) ||
		(skill == P_DART) ||
		(skill == P_SHURIKEN) ||
		(skill == P_BOOMERANG) ||
		is_sickle(ammo) ||
		(ammo->oartifact == ART_AMHIMITL)
		) {
		/* Skill based bonus */
		int magr_wepskill;
		if (youagr)
			magr_wepskill = P_SKILL(weapon_type((launcher && launcher->oartifact != ART_PEN_OF_THE_VOID) ? launcher : ammo));
		else if(magr->mformication || magr->mscorpions || magr->mcaterpillars)
			magr_wepskill = P_UNSKILLED;
		else
			magr_wepskill = m_martial_skill(magr->data, magr);

		if(launcher && launcher->otyp == TWINGUN_SHANTA){
			//No bonus shots from skill, base rof is 2
			multishot = 1;
		}
		else if(launcher && check_oprop(launcher, OPROP_SAMOW)){
			//No bonus shots from skill
			multishot = 1;
		}
		else {
			switch (magr_wepskill) {
				default:
					multishot = 1; break;
				case P_SKILLED:
					multishot = 2; break;
				case P_EXPERT:
					multishot = 3; break;
			}
			//Counterpart to +1 melee attack, unlike other cases requires skill in the weapon used.
			if(youagr && Role_if(PM_KENSEI) && multishot > 1 && !Upolyd && u.ulevel >= 30){
				minmulti++;
				multishot++;
			}
		}

		if(youagr ? QuickDraw : mon_resistance(magr, QUICK_DRAW)){
			if(multishot > 2){
				minmulti++;
				multishot--;
			}
			else
				multishot++;
		}

		/* The legendary Longbow increases skilled RoF */
		if (launcher && (
			launcher->oartifact == ART_LONGBOW_OF_DIANA ||
			launcher->oartifact == ART_BELTHRONDING))
			multishot++;

		/* Heavy machine gun gets a large skill-based RoF bonus */
		if (launcher && launcher->otyp == HEAVY_MACHINE_GUN)
			multishot *= 2;

		/* Role-based RoF bonus */
		switch (youagr ? Role_switch : monsndx(magr->data)) {
		case PM_CAVEMAN:
			if (skill == P_SLING) multishot++;
			break;
		case PM_RANGER:
			multishot++;
			if(!Upolyd && u.ulevel >= 14)
				minmulti++;
			if(!Upolyd && u.ulevel >= 30)
				multishot++;
			if (launcher && launcher->oartifact == ART_LONGBOW_OF_DIANA) minmulti++;//Max and min for Rangers
			if (Race_if(PM_ELF) && launcher && launcher->oartifact == ART_BELTHRONDING) minmulti++;//Max and min for Rangers
			break;
		case PM_ROGUE:
			if (skill == P_DAGGER){
				if(QuickDraw)
					minmulti++;
				else
					multishot++;
			}
			break;
		case PM_NINJA:
		case PM_SAMURAI:
			if (ammo->otyp == YA && launcher && launcher->otyp == YUMI) multishot++;
			break;
		case PM_KNIGHT:
		case PM_WIZARD:
			if (skill == P_DAGGER) multishot -= 3;	/* very bad at throwing daggers, but good at stabbing with them */
		default:
			break;	/* No bonus */
		}
		if(youagr && Role_if(PM_MADMAN) && Race_if(PM_YUKI_ONNA)){
			if (ammo->otyp == YA && launcher && launcher->otyp == YUMI) multishot++;
		}
		/* Race-based RoF bonus */
		if ((youagr ? Race_if(PM_ELF) : is_elf(magr->data)) && (
			(ammo->otyp == ELVEN_ARROW && launcher && launcher->otyp == ELVEN_BOW) ||
			(ammo->oartifact == ART_SICKLE_MOON && !launcher) ||
			(launcher && launcher->oartifact == ART_BELTHRONDING) //double bonus for Elves
			))
			multishot++;
		if ((youagr ? (RACE_IF_DROW_MYRKALFR) : is_drow(magr->data)) && (
			(ammo->oartifact == ART_SICKLE_MOON && !launcher)
			))
			multishot++;
		if ((youagr ? Race_if(PM_ORC) : is_orc(magr->data)) && (
			(ammo->otyp == ORCISH_ARROW && launcher && launcher->otyp == ORCISH_BOW)
			))
			multishot++;
	}

	/* Okay. */
	if (youagr && barrage) {
		/* Spirit power barrage maximized multishot */
		multishot += u.ulevel / 10 + 1 + minmulti;
	}
	else {
		/* normal behaviour: randomize multishot */
		multishot = rn1(multishot, minmulti);
	}

	/* The Sansara Mirror doubles your multishooting ability,
	 * as does the dual Pen of the Void (while Eve is bound) */
	if (youagr && (
		(uwep && uwep->oartifact == ART_SANSARA_MIRROR) ||
		(uswapwep && uswapwep->oartifact == ART_SANSARA_MIRROR) ||
		(launcher && launcher->oartifact == ART_PEN_OF_THE_VOID && (mvitals[PM_ACERERAK].died > 0))
		)) multishot *= 2;

	/* Crossbow artifact bonuses that are inconsistently applied after most other adjustments. Grr. */
	if (launcher && launcher->oartifact){
		if (launcher->oartifact == ART_WRATHFUL_SPIDER) multishot += rn2(8);
		else if (launcher->oartifact == ART_ROGUE_GEAR_SPIRITS) multishot = 2;
	}

	/* limit multishot by shotlimit */
	if (shotlimit > 0 && multishot > shotlimit)
		multishot = shotlimit;

	/* Firearms have a built-in rate of fire.
	 * Rate of fire is intrinsic to the weapon - cannot be user selected except via altmode
	 * (currently oc_rof conflicts with wsdam)
	 */
	if (launcher && is_firearm(launcher)) {
		if (launcher->otyp == BFG){
			if (objects[(ammo)->otyp].w_ammotyp == WP_BULLET)       multishot += 2 * (objects[(launcher->otyp)].oc_rof);
			else if (objects[(ammo)->otyp].w_ammotyp == WP_SHELL)   multishot += 1.5*(objects[(launcher->otyp)].oc_rof);
			else if (objects[(ammo)->otyp].w_ammotyp == WP_GRENADE) multishot += 1 * (objects[(launcher->otyp)].oc_rof);
			else if (objects[(ammo)->otyp].w_ammotyp == WP_ROCKET)  multishot += 0.5*(objects[(launcher->otyp)].oc_rof);
			else multishot += (objects[(launcher->otyp)].oc_rof);
		}
		else if (objects[(launcher->otyp)].oc_rof)
			multishot += (objects[(launcher->otyp)].oc_rof - 1);
		if (launcher->altmode == WP_MODE_SINGLE)
			/* weapons switchable b/w full/semi auto */
			multishot = 1;
		else if (launcher->altmode == WP_MODE_BURST)
			multishot = ((multishot > 5) ? (multishot / 3) : 1);
		/* else it is auto == no change */
	}

	/* The Fluorite Octet can be thrown (by hand) as many as wanted at once */
	if (ammo->oartifact == ART_FLUORITE_OCTAHEDRON && !launcher)
		multishot = shotlimit ? shotlimit : 8;

	/* For most things, limit multishot to ammo supply */
	if ((long)multishot > ammo->quan && !(
		check_oprop(ammo, OPROP_RETRW) ||
		(arti_returning(ammo) && objects[ammo->otyp].oc_merge) ||
		(launcher && is_blaster(launcher))
		))
		multishot = (int)ammo->quan;

	/* Blasters limit multishot to charge */
	if (launcher && is_blaster(launcher) &&
		multishot > launcher->ovar1_charges)
		multishot = launcher->ovar1_charges;

	/* minimum multishot of 1*/
	if (multishot < 1)
		multishot = 1;

	return multishot;
}

/*
 * calc_range()
 *
 * Calculates the maximum range of the projectile
 *
 * Assumes launcher is an appropriate launcher of ammo
 *
 * Is significantly stripped-down for non-player magr.
 */
int
calc_range(magr, ammo, launcher, hurtle_dist)
struct monst * magr;
struct obj * ammo;
struct obj * launcher;
int * hurtle_dist;
{
	boolean youagr = (magr && magr == &youmonst);
	int range = 1;
	int urange;
	
	/* The player's range is based on strength */
	/* Even for crossbows, for some reason. */
	if (youagr) {
		urange = (int)(ACURRSTR) / 2;
		int heaviness = (weight(ammo) / ammo->quan);	/* we want the weight of 1 projectile */
		/* balls are easy to throw or at least roll */
		/* also, this ensures the maximum range of a ball is greater
		* than 1, so the effects from throwing attached balls are
		* actually possible
		*/
		if (ammo->otyp == BALL)
			range = urange - (heaviness / 100);
		else
			range = urange - (heaviness / 40);
		if (ammo == uball) {
			if (u.ustuck)
				range = 1;
			else if (range >= 5)
				range = 5;
		}
		if (range < 1)
			range = 1;
	}
	else {
		/* monsters have a set base range and don't care about the weight of their ammo */
		urange = range = BOLT_LIM;
	}

	/* launched projectiles get increased range */
	if (launcher) {
		/* some things maximize range */
		if ((launcher->oartifact == ART_LONGBOW_OF_DIANA) ||
			(launcher->oartifact == ART_XIUHCOATL) ||
			(launcher->oartifact == ART_PEN_OF_THE_VOID && launcher->ovara_seals&SEAL_EVE && mvitals[PM_ACERERAK].died > 0)
			) {
			range = 1000;
		}
		else if (launcher->oartifact == ART_PEN_OF_THE_VOID && launcher->ovara_seals&SEAL_EVE) {
			/* the pen, being an athame, has a conflict between oc_range and oc_wsdam */
			range = 8;	/* arbitrary */
		}
		else if (objects[(launcher->otyp)].oc_range) {
			/* some launchers specify range (firearms specifically) */
			range = objects[(launcher->otyp)].oc_range;
		}
		else {
			/* other launchers give a small range boost */
			range += 1;
		}
	}
	else if (is_ammo(ammo) && ammo->oclass != GEM_CLASS && !is_grenade(ammo)) {
		/* non-rock non-spear non-grenade ammo is poorly thrown */
		range /= 2;
	}

	/* Monsters don't hurtle */
	if (youagr && (Weightless || Levitation)) {
		/* action, reaction... */
		urange -= range;
		if (urange < 1) urange = 1;
		range -= urange;
		if (range < 1) range = 1;

		*hurtle_dist = urange;
	}
	else {
		*hurtle_dist = 0;
	}

	if (is_boulder(ammo))
		range = 20;		/* you must be giant */
	else if (is_boomerang(ammo))
		range = 10;		/* boomerangs must have range 10 to complete their arc */
	else if (ammo->oartifact == ART_MJOLLNIR) //But the axe of D Lords can be thrown
		range = (range + 1) / 2;	/* it's heavy */
	else if (ammo == uball && u.utrap && u.utraptype == TT_INFLOOR)
		range = 1;
	if (ammo->otyp == BREAKING_WHEEL && ammo->ovar1_wheelspeed > 0)
		range *= ammo->ovar1_wheelspeed;

	if (Underwater) {
		if (range > 1)
			range = 1;
		if (*hurtle_dist > 1)
			*hurtle_dist = 1;
	}

	return range;
}

/*
 * dothrow()
 *
 * Player's ('t') command
 * 
 * Asks for something to throw.
 */
int
dothrow()
{
	struct obj * ammo;
	struct obj * launcher;
	int oldmulti = multi, result, shotlimit;
	char *oldsave_cm = save_cm;

	if (nolimbs(youracedata)) {
		You("are physically incapable of throwing anything.");
		return MOVE_CANCELLED;
	}
	if (check_capacity((char *)0)) {
		return MOVE_CANCELLED;
	}

	/* get object to throw */
	static NEARDATA const char toss_objs[] =
	{ ALLOW_COUNT, COIN_CLASS, ALL_CLASSES, WEAPON_CLASS, 0 };
	/* different default choices when wielding a sling (gold must be included) */
	static NEARDATA const char bullets[] =
	{ ALLOW_COUNT, COIN_CLASS, ALL_CLASSES, GEM_CLASS, 0 };

	ammo = getobj(uslinging() ? bullets : toss_objs, "throw");

	if (!ammo)
		return MOVE_CANCELLED;

	/* kludge to work around parse()'s pre-decrement of 'multi' */
	shotlimit = (multi || save_cm) ? multi + 1 : 0;
	multi = 0;		/* reset; it's been used up */

	/* try to find a wielded launcher */
	if (ammo != uwep && ammo != uswapwep &&
		ammo_and_launcher(ammo, uwep) && !is_blaster(uwep))
		launcher = uwep;
	else if (ammo != uwep && ammo != uswapwep &&
		ammo_and_launcher(ammo, uswapwep) && u.twoweap && !is_blaster(uswapwep))
		launcher = uswapwep;
	else
		launcher = (struct obj *)0;

	/* go to the next step */
	result = uthrow(ammo, launcher, shotlimit, FALSE, FALSE);

	save_cm = oldsave_cm;
	return (result);
}

int
ufire_blaster(struct obj *launcher, int shotlimit)
{
	/* blasters need to generate their ammo on the fly */
	struct obj * ammo = (struct obj *)0;
	int result = MOVE_CANCELLED;
					/* do we have enough charge to fire? */
	if (!launcher->ovar1_charges || (launcher->otyp == MASS_SHADOW_PISTOL && (!launcher->cobj || Has_contents(launcher->cobj)))) {
		if (launcher->otyp == RAYGUN) You("push the firing stud, but nothing happens.");
		else pline("Nothing happens when you pull the trigger.");
		/* nothing else happens */
	}
	else {
		switch (launcher->otyp) {
			case CUTTING_LASER:
			case HAND_BLASTER:
			case ARM_BLASTER:
			case MASS_SHADOW_PISTOL:
			case CARCOSAN_STING:
				ammo = blaster_ammo(launcher);
				break;
			case RAYGUN:
				/* create fake ammo in order to calculate multishot correctly */
				ammo = blaster_ammo(launcher);
				if (getdir((char *)0))
					result = zap_raygun(launcher, calc_multishot(&youmonst, ammo, launcher, shotlimit), shotlimit);
				/* destroy ammo and don't go through uthrow */
				obfree(ammo, 0);
				ammo = (struct obj *)0;
				break;
			default:
				impossible("Unhandled blaster %d!", launcher->otyp);
				break;
		}
		/* always destroy ammo fired from a blaster */
		if (ammo) {
			if (launcher->otyp == MASS_SHADOW_PISTOL)
				ammo->ovar1_projectileSkill = -P_FIREARM;	/* special case to use FIREARM skill instead of SLING */

			result = uthrow(ammo, launcher, shotlimit, TRUE, FALSE);
			/* and now delete the ammo object we created */
			obfree(ammo, 0);
		}
	}
	return result;
}

/* Returns a free stack of launcher's conjured arrows; the caller must obfree() it */
struct obj *
mk_conjured_arrows(struct obj *launcher)
{
	struct obj *arrow = mksobj(SILVER_ARROW, MKOBJ_NOINIT);
	arrow->spe = max(7, launcher->spe);
	arrow->blessed = launcher->blessed;
	arrow->cursed = launcher->cursed;
	arrow->quan = 30;		/* Make more than enough so that we are always able to manually destroy the excess */
	if (check_oprop(launcher, OPROP_SAMOW))
		add_oprop(arrow, OPROP_VORPW);
	fix_object(arrow);
	return arrow;
}

/*
 * dofire()
 *
 * Player's ('f') command
 */
int
dofire()
{
	int oldmulti = multi;
	int result = MOVE_CANCELLED;
	int shotlimit = 0;
	char *oldsave_cm = save_cm;

	if (check_capacity((char *)0))
		return MOVE_CANCELLED;

	/*
	 * Since some characters shoot multiple missiles at one time,
	 * allow user to specify a count prefix for 'f' or 't' to limit
	 * number of items thrown (to avoid possibly hitting something
	 * behind target after killing it, or perhaps to conserve ammo).
	 *
	 * The number specified can never increase the number of missiles.
	 * Using ``5f'' when the shooting skill (plus RNG) dictates launch
	 * of 3 projectiles will result in 3 being shot, not 5.
	 */
	shotlimit = (multi || save_cm) ? multi + 1 : 0;
	multi = 0;		/* reset; it's been used up */

	if (u.quivered_spell) {
		return spelleffects(spellid_to_spellno(u.quivered_spell), FALSE, 0);
	}

	/* __ You have something ready to fire __ */
	if (!nolimbs(youracedata)) {
		/* Fire loaded launchers and blasters */
		if ((uwep && ((uquiver && ammo_and_launcher(uquiver, uwep)) || is_blaster(uwep))) ||
			(uswapwep && ((uquiver && ammo_and_launcher(uquiver, uswapwep)) || is_blaster(uswapwep)) && u.twoweap)
			)
		{
			struct obj * launcher;
			int hand;

			/* verify twoweapon status */
			if (u.twoweap && !test_twoweapon())
				untwoweapon();

			/* do mainhand, then offhand (if twoweaponing) */
			for (hand = 0; hand < (u.twoweap ? 2 : 1); hand++) {
				launcher = (!hand ? uwep : uswapwep);
				if (!launcher || !((uquiver && ammo_and_launcher(uquiver, launcher)) || is_blaster(launcher)))
					continue;

				if (uquiver && ammo_and_launcher(uquiver, launcher)) {
					/* simply fire uquiver from the launcher */
					result |= uthrow(uquiver, launcher, shotlimit, FALSE, FALSE);
				}
				else if (is_blaster(launcher)) {
					result |= ufire_blaster(launcher, shotlimit);
				}
			}
			if(result != MOVE_CANCELLED)
				result &= ~MOVE_CANCELLED; //Something else got | in, remove the initial "it was cancelled" result.
			return result;
		}

		/* Throw quivered throwing weapons */
		if (uquiver && throwing_weapon(uquiver)) {
			return uthrow(uquiver, (struct obj *)0, shotlimit, FALSE, FALSE);
		}

		/* Throw wielded weapon -- mainhand only */
		if ((uwep && (!uquiver || (is_ammo(uquiver) && !ammo_and_launcher(uquiver, uwep)))) && (
			(uwep->oartifact == ART_KHAKKHARA_OF_THE_MONKEY) ||
			(uwep->oartifact == ART_RUYI_JINGU_BANG) ||
			(uwep->oartifact == ART_SICKLE_OF_THUNDERBLASTS) ||
			(uwep->oartifact == ART_AMHIMITL) ||
			(uwep->oartifact == ART_SICKLE_MOON) ||
			check_oprop(uwep, OPROP_RETRW) ||
			(uwep->oartifact == ART_MJOLLNIR && Role_if(PM_VALKYRIE) && ACURR(A_STR) == STR19(25)) ||
			(uwep->oartifact == ART_ANNULUS && (uwep->otyp == CHAKRAM || uwep->otyp == LIGHTSABER)) ||
			(uwep->oartifact == ART_AXE_OF_THE_DWARVISH_LORDS && Race_if(PM_DWARF) && ACURR(A_STR) == STR19(25)) ||
			(uwep->otyp == BREAKING_WHEEL && uwep->ovar1_wheelspeed > 0 && Insight >= 20) ||
			(uwep->oartifact == ART_AMALGAMATED_SKIES && artinstance[ART_SKY_REFLECTED].ZerthOtyp == BREAKING_WHEEL && Insight >= 20) ||
			(!is_blaster(uwep) && uandroid)
			// (uwep->oartifact == ART_SICKLE_MOON)
			)) {
			return uthrow(uwep, (struct obj *)0, shotlimit, FALSE, FALSE);
		}

		/* Holy Moonlight Sword's magic blast -- mainhand only */
		if (uwep && uwep->oartifact == ART_HOLY_MOONLIGHT_SWORD && uwep->lamplit && (u.uen >= 25 || (uquiver && (uquiver->otyp == BLOOD_BULLET || uquiver->otyp == BLOOD_SPEAR)))){
			int n = 2;
			if(u.explosion_up){
				int out = 2;
				int count = u.explosion_up;
				while(count >= out){
					count -= out;
					n++;
					out += 1;
				}
				if(count > rn2(out)){
					n++;
				}
			}
			int dmg = d(n, 12) + n * uwep->spe;
			int range = (Double_spell_size) ? 6 : 3;
			xchar lsx, lsy, sx, sy;
			struct monst *mon;
			struct obj *bullet = 0;
			sx = u.ux;
			sy = u.uy;
			if (!getdir((char *)0) || !(u.dx || u.dy)) return MOVE_CANCELLED;
			if(uquiver && uquiver->otyp == BLOOD_SPEAR){
				bullet = splitobj(uquiver, 1L);
				obj_extract_self(bullet);
				bullet->was_thrown = TRUE;
			}
			else if(uquiver && uquiver->otyp == BLOOD_BULLET){
				useup(uquiver);
			}
			else
				losepw(25);
			/* also swing in the direction chosen */
			flags.forcefight = 1;
			domove();
			flags.forcefight = 0;

			if (u.uswallow){
				explode(u.ux, u.uy, AD_MAGM, WAND_CLASS, (d(n, 12) + n * uwep->spe) * ((Double_spell_size) ? 3 : 2) / 2, EXPL_CYAN, 1 + !!Double_spell_size);
				return MOVE_STANDARD;
			}
			else {
				while (--range >= 0){
					lsx = sx; sx += u.dx;
					lsy = sy; sy += u.dy;
					if (isok(sx, sy) && isok(lsx, lsy) && !IS_STWALL(levl[sx][sy].typ)) {
						mon = m_at(sx, sy);
						if (mon){
							explode(sx, sy, AD_MAGM, WAND_CLASS, dmg * ((Double_spell_size) ? 3 : 2) / 2, EXPL_CYAN, 1 + !!Double_spell_size);
							if(bullet){
								place_object(bullet, sx, sy);
								bullet = 0;
							}
							break;//break loop
						}
						else {
							tmp_at(DISP_BEAM, cmap_to_glyph(S_digbeam));
							tmp_at(sx, sy);
							if (cansee(sx, sy)) delay_output();
							tmp_at(DISP_END, 0);
						}
					}
					else {
						explode(lsx, lsy, AD_MAGM, WAND_CLASS, dmg * ((Double_spell_size) ? 3 : 2) / 2, EXPL_CYAN, 1 + !!Double_spell_size);
						if(bullet){
							place_object(bullet, lsx, lsy);
							bullet = 0;
						}
						break;//break loop
					}
				}
				if(bullet){
					place_object(bullet, sx, sy);
					newsym(sx, sy);
					bullet = 0;
				}
				return MOVE_STANDARD;
			}
		}

		/* Rogue Gear Spirits' auto-generated ammo -- mainhand only */
		if (uwep && (!uquiver || (is_ammo(uquiver) && !ammo_and_launcher(uquiver, uwep))) && uwep->oartifact == ART_ROGUE_GEAR_SPIRITS && !Is_spire(&u.uz)){
			struct obj *bolt = mksobj(CROSSBOW_BOLT, MKOBJ_NOINIT);
			bolt->spe = max(0, uwep->spe);
			bolt->blessed = uwep->blessed;
			bolt->cursed = uwep->cursed;
			bolt->objsize = MZ_SMALL;
			bolt->quan = 10;		/* Make more than enough so that we are always able to manually destroy the excess */
			fix_object(bolt);
			result = uthrow(bolt, uwep, shotlimit, TRUE, FALSE);
			obfree(bolt, 0);
			return result;
		}
		if (uwep && (!uquiver || (is_ammo(uquiver) && !ammo_and_launcher(uquiver, uwep)))
			&& (check_oprop(uwep, OPROP_AAMOW) || check_oprop(uwep, OPROP_SAMOW)) && !Is_spire(&u.uz)
		){
			struct obj *arrow = mk_conjured_arrows(uwep);
			result = uthrow(arrow, uwep, shotlimit, TRUE, FALSE);
			obfree(arrow, 0);
			return result;
		}
	}/* !notake */

	if (attacktype(youracedata, AT_BREA)
		|| attacktype(youracedata, AT_BRSH)
	)
		return dobreathe(youracedata);

	if (attacktype(youracedata, AT_SPIT))
		return dospit();

	if (attacktype(youracedata, AT_ARRW)) {
		struct attack * attk = attacktype_fordmg(youracedata, AT_ARRW, AD_ANY);
		if (getdir((char *)0)) {
			/* fire d(n,d) projectiles */
			result |= xfirey(&youmonst, attk, 0, 0, d(attk->damn, attk->damd));

			if (result) {
				return MOVE_STANDARD;
			}
			else {
				/* nothing shot, but we messaged, so we have to end here */
				pline("You have nothing to intrinsically shoot!");
				return MOVE_INSTANT;
			}
		}
	}

	/* __ You didn't have anything good ready to fire __ */
	if (!nolimbs(youracedata)) {
		/* Throw any old garbage we have quivered */
		if (uquiver) {
			return uthrow(uquiver, (struct obj *)0, shotlimit, FALSE, FALSE);
		}
		else {
			/* We don't have anything that should be done automatically at this point. */
			if (!flags.autoquiver) {
				/* Don't automatically fill the quiver */
				You("have no ammunition readied!");
				if (iflags.quiver_fired)
					dowieldquiver(); /* quiver_fired */
				if (!uquiver)
					return(dothrow());
			}
			else {
				autoquiver();
				if (!uquiver) {
					You("have nothing appropriate for your quiver!");
					return(dothrow());
				}
				else {
					You("fill your quiver:");
					prinv((char *)0, uquiver, 0L);
				}
			}
		}

		/* Fire now-loaded launchers. We can ignore blasters, because that would have been caught above and didn't care about uquiver */
		if ((uwep && (uquiver && ammo_and_launcher(uquiver, uwep))) ||
			(uswapwep && (uquiver && ammo_and_launcher(uquiver, uswapwep)))
			)
		{
			struct obj * launcher;
			int hand;
			int result = MOVE_CANCELLED;

			/* verify twoweapon status */
			if (u.twoweap && !test_twoweapon())
				untwoweapon();

			/* do mainhand, then offhand (if twoweaponing) */
			for (hand = 0; hand < (u.twoweap ? 2 : 1); hand++) {
				launcher = (!hand ? uwep : uswapwep);
				if (!launcher || !(uquiver && ammo_and_launcher(uquiver, launcher)))
					continue;

				if (uquiver && ammo_and_launcher(uquiver, launcher)) {
					/* simply fire uquiver from the launcher */
					result = uthrow(uquiver, launcher, shotlimit, FALSE, FALSE);
				}
			}
			return result;
		}

		/* Throw whaterver it was we quivered */
		if (uquiver) {
			return uthrow(uquiver, (struct obj *)0, shotlimit, FALSE, FALSE);
		}
	}

	/* print message if we were unable to fire anything due to our form */
	if (nolimbs(youracedata)) {
		You("are physically incapable of doing that.");
	}

	/* Fall through: we did nothing */
	return MOVE_CANCELLED;
}

/* 
 * blaster_ammo()
 * 
 * Creates appropriate ammo for blaster
 */
struct obj *
blaster_ammo(blaster)
struct obj * blaster;
{
	struct obj * ammo = (struct obj *)0;

	switch (blaster->otyp) {
	case CUTTING_LASER:
		ammo = mksobj(LASER_BEAM, MKOBJ_NOINIT);
		break;
	case HAND_BLASTER:
		ammo = mksobj(BLASTER_BOLT, MKOBJ_NOINIT);
		break;
	case ARM_BLASTER:
		ammo = mksobj(HEAVY_BLASTER_BOLT, MKOBJ_NOINIT);
		break;
	case CARCOSAN_STING:
		ammo = mksobj(CARCOSAN_BOLT, MKOBJ_NOINIT);
		break;
	case MASS_SHADOW_PISTOL:
		if (blaster->cobj) {
			ammo = mksobj(blaster->cobj->otyp, MKOBJ_NOINIT);
			ammo->oartifact = blaster->cobj->oartifact;
		}
		else
			ammo = mksobj(ROCK, MKOBJ_NOINIT);	/* should not happen */
		break;
	case RAYGUN:
		/* create fake ammo in order to calculate multishot correctly */
		ammo = mksobj(LASER_BEAM, MKOBJ_NOINIT);
		break;
	default:
		impossible("Unhandled blaster %d!", blaster->otyp);
		break;
	}

	ammo->blessed = blaster->blessed;
	ammo->cursed = blaster->cursed;
	ammo->spe = blaster->spe;
	ammo->objsize = blaster->objsize;

	return ammo;
}


#define SPREAD_BARRELS 3
#define shoots_spread(launcher) ((launcher) && (launcher)->otyp == DUCK_S_FOOT_PISTOL)

/* Rotates the direction of fire to that of the given barrel: 0 is straight ahead, 1 and 2 are 45 degrees to either side. */
STATIC_OVL void
spread_direction(int barrel, int * dx, int * dy)
{
	int odx = *dx, ody = *dy;

	if (barrel == 1) {
		*dx = sgn(odx + ody);
		*dy = sgn(ody - odx);
	}
	else if (barrel == 2) {
		*dx = sgn(odx - ody);
		*dy = sgn(odx + ody);
	}
}

/* Fires all of launcher's barrels at once, or as many as there is ammo for. Returns MM_* flags. */
STATIC_OVL int
shoot_spread(struct monst * magr, struct obj * ammo, struct obj * launcher, int dx, int dy, int dz, int range, boolean forcedestroy)
{
	struct volley_shot shots[SPREAD_BARRELS];
	int nshots = (int) min((long) SPREAD_BARRELS, ammo->quan);
	int i;

	for (i = 0; i < nshots; i++) {
		struct volley_shot * shot = &shots[i];

		shot->ammo = ammo;
		shot->vpointer = (void *) launcher;
		shot->x = x(magr);
		shot->y = y(magr);
		shot->dx = dx;
		shot->dy = dy;
		shot->dz = dz;
		shot->range = range;
		spread_direction(i, &shot->dx, &shot->dy);
		shot->impaired = misthrow(magr, ammo, launcher, TRUE, &shot->dx, &shot->dy, &shot->dz);
	}
	return projectile_volley(magr, shots, nshots, HMON_PROJECTILE|HMON_FIRED, forcedestroy);
}

/* Returns TRUE if the first creature in line with either side barrel is you, your pet, or (if magr isn't tame) a peaceful. */
STATIC_OVL boolean
spread_endangers_friends(struct monst * magr, int dx, int dy)
{
	int barrel, dist;

	for (barrel = 1; barrel < SPREAD_BARRELS; barrel++) {
		int sdx = dx, sdy = dy;
		int x = x(magr), y = y(magr);

		spread_direction(barrel, &sdx, &sdy);
		for (dist = 0; dist < BOLT_LIM; dist++) {
			struct monst * mtmp;

			x += sdx;
			y += sdy;
			if (!isok(x, y) || !ZAP_POS(levl[x][y].typ) || closed_door(x, y))
				break;
			mtmp = creature_at(x, y);
			if (mtmp) {
				if (mtmp == &youmonst || mtmp->mtame || (mtmp->mpeaceful && !magr->mtame))
					return TRUE;
				break;
			}
		}
	}
	return FALSE;
}

/* 
 * uthrow()
 * 
 * Get firing direction from player, calculate multishot,
 * call projectile().
 */
int
uthrow(struct obj *ammo, struct obj *launcher, int shotlimit, boolean forcedestroy, boolean forcefire)
{
	int multishot;
	int hurtle_dist = 0;
	int otyp = 0;
	/* ask "in what direction?" */
	/* needs different code depending on if GOLDOBJ is enabled */

	if (!forcefire && !getdir((char *)0)) {
#ifndef GOLDOBJ
		if (ammo->oclass == COIN_CLASS) {
			u.ugold += ammo->quan;
			flags.botl = 1;
			dealloc_obj(ammo);
		}
#else
		freeinv(ammo);
		addinv(ammo);
#endif
		return MOVE_CANCELLED;
	}

	/* reasons we can't throw ammo */
	if (!canletgo(ammo, "throw"))
		return MOVE_CANCELLED;
	if ((ammo->oartifact == ART_MJOLLNIR ||
		ammo->oartifact == ART_AXE_OF_THE_DWARVISH_LORDS) &&
		ammo != uwep) {
		pline("%s must be wielded before it can be thrown.",
			The(xname(ammo)));
		return MOVE_CANCELLED;
	}
	if (((ammo->oartifact == ART_MJOLLNIR ||
		ammo->oartifact == ART_AXE_OF_THE_DWARVISH_LORDS) && ACURR(A_STR) < STR19(25))
		|| (is_boulder(ammo) && !throws_rocks(youracedata) && !(u.sealsActive&SEAL_YMIR))) {
		pline("It's too heavy.");
		return MOVE_STANDARD;
	}
	if (!u.dx && !u.dy && !u.dz) {
		You("cannot throw an object at yourself.");
		return MOVE_CANCELLED;
	}
	if (welded(ammo)) {
		weldmsg(ammo);
		return MOVE_STANDARD;
	}
	if (ammo == uwep && uwep->oartifact == ART_MORTAL_BLADE && yesno("Release the Mortal Blade?", TRUE) == 'n')
		return MOVE_CANCELLED;

	/* blasters */
	if (launcher && is_blaster(launcher)) {
		/* we're using charge */
		check_unpaid(launcher);
		/* unbind seals if we break taboos */
		if (launcher->ostolen && u.sealsActive&SEAL_ANDROMALIUS) unbind(SEAL_ANDROMALIUS, TRUE);
		/* degrade engravings on this spot (less) */
		u_wipe_engr(1);
	}
	/* non-blasters */
	else
	{
		/* unbind seals if we break taboos */
		if (ammo->ostolen && u.sealsActive&SEAL_ANDROMALIUS) unbind(SEAL_ANDROMALIUS, TRUE);
		if (breaktest(ammo) && u.sealsActive&SEAL_ASTAROTH) unbind(SEAL_ASTAROTH, TRUE);
		if ((ammo->otyp == EGG) && u.sealsActive&SEAL_ECHIDNA) unbind(SEAL_ECHIDNA, TRUE);
		if(launcher && is_firearm(launcher)){
			/* degrade engravings on this spot (less) */
			u_wipe_engr(1);
		}
		else {
			/* degrade engravings on this spot */
			u_wipe_engr(2);
		}
	}

	/* you touch the rubber chicken */
	if (!uarmg && !Stone_resistance && (ammo->otyp == CORPSE &&
		touch_petrifies(&mons[ammo->corpsenm]))) {
		You("throw the %s corpse with your bare %s.",
			mons[ammo->corpsenm].mname, body_part(HAND));
		Sprintf(killer_buf, "%s corpse", an(mons[ammo->corpsenm].mname));
		instapetrify(killer_buf);
	}

	/* get multishot calculation */
	multishot = calc_multishot(&youmonst, ammo, launcher, shotlimit);
	int nfired = multishot;	/* total projectiles, not trigger pulls */
	if (shoots_spread(launcher)) {
		multishot = (int) min((long) multishot, (ammo->quan + SPREAD_BARRELS - 1) / SPREAD_BARRELS);
		nfired = (int) min((long) multishot * SPREAD_BARRELS, ammo->quan);
	}

	m_shot.s = (launcher) ? TRUE : FALSE;
	m_shot.o = ammo->otyp;
	m_shot.n = multishot;
	m_shot.x = ammo;
	
	if (!shotlimit && ammo->oartifact == ART_FLUORITE_OCTAHEDRON)
		shotlimit = m_shot.n;

	otyp = ammo->otyp;
	/* give a message if shooting more than one, or if player attempted to specify a count */
	if (ammo->oartifact == ART_FLUORITE_OCTAHEDRON){
		if (!m_shot.s){
			if (shotlimit && shotlimit < ammo->quan) You("throw %d Fluorite %s.", shotlimit, shotlimit > 1 ? "Octahedra" : "Octahedron");
			else if (ammo->quan == 8) You("throw the Fluorite Octet.");
			else You("throw %ld Fluorite %s.", ammo->quan, ammo->quan > 1 ? "Octahedra" : "Octahedron");
		}
		else if (multishot > 1 || shotlimit > 0) {
			if (ammo->quan > 1) You("shoot %d Fluorite %s.",
				multishot,	/* (might be 1 if player gave shotlimit) */
				(multishot == 1) ? "Octahedron" : "Octahedra");
		}
	}
	else if (nfired > 1 || shotlimit > 0) {
		/* "You shoot N arrows." or "You throw N daggers." */
		if (ammo->quan > 1) {
			You("%s %d %s.",
				m_shot.s ? "shoot" : "throw",
				nfired,	/* (might be 1 if player gave shotlimit) */
				(nfired == 1) ? singular(ammo, xname) : xname(ammo));
		}
		else if (multishot > 1 || shotlimit > 0) {
			You("%s %s %d time%s.",
				m_shot.s ? "shoot" : "throw",
				the(xname(ammo)),
				multishot,
				(multishot != 1 ? "s" : ""));	/* (might be 1 if player gave shotlimit) */
		}
	}
	if(launcher && is_firearm(launcher)){
		/* bang! */
		wake_nearto_noisy(u.ux, u.uy, (nfired+1)*2);
	}

	/* get range calculation */
	int range = calc_range(&youmonst, ammo, launcher, &hurtle_dist);
	boolean takenfromyourinv = (ammo->where == OBJ_INVENT);

	/* call projectile() to shoot n times */
	for (m_shot.i = 1; m_shot.x && m_shot.i <= m_shot.n; m_shot.i++) {
		/* note: we actually don't care if the projectile hit anything */
		if (shoots_spread(launcher)) {
			(void)shoot_spread(&youmonst, m_shot.x, launcher, u.dx, u.dy, u.dz, range, forcedestroy);
		}
		else {
			int dx = u.dx, dy = u.dy, dz = u.dz;
			boolean impaired = misthrow(&youmonst, m_shot.x, launcher, m_shot.s, &dx, &dy, &dz);
			(void)projectile(&youmonst, m_shot.x, launcher, HMON_PROJECTILE|(m_shot.s ? HMON_PROJECTILE|HMON_FIRED : 0),
				u.ux, u.uy, dx, dy, dz, range, forcedestroy, TRUE, impaired);
		}
		if (Weightless || Levitation)
			hurtle(-u.dx, -u.dy, hurtle_dist, TRUE, TRUE);
	}
	if (m_shot.i <= m_shot.n)
		Your("firing is cut short!");

	/* end */
	m_shot.n = m_shot.i = 0;
	m_shot.o = STRANGE_OBJECT;
	m_shot.s = FALSE;
	m_shot.x = (struct obj *)0;
	/* madness on losing an object */
	if (takenfromyourinv && roll_madness(MAD_TALONS)) {
		You("panic after throwing your property!");
		HPanicking += 1+rnd(6);
	}

	if(otyp == SHURIKEN && (Role_if(PM_MONK)))
		return MOVE_PARTIAL;	/* this might have taken time */
	else
		return (launcher) ? MOVE_FIRED : MOVE_STANDARD;	/* this took time */
}

/* misthrow()
 *
 * Sometimes, creatures don't throw their projectiles where they want
 * 
 * This function makes that happen by adjusting dx/dy/dz.
 *
 * returns TRUE if throw is impaired.
 */
boolean
misthrow(magr, ammo, launcher, fired, dx, dy, dz)
struct monst * magr;
struct obj * ammo;
struct obj * launcher;
boolean fired;
int * dx;
int * dy;
int * dz;
{
	boolean youagr = (magr == &youmonst);
	boolean impaired = FALSE;

	/* mis-throw/fire can change the direction of the projectile */
	if (/* needs a creature to be involved in throwing the projectile */
		magr && (((
		/* cursed ammo */
		(ammo->cursed && !(youagr ? Weldproof : is_weldproof_mon(magr)))
		||
		/* or flintlock */
		(fired && launcher && launcher->otyp == FLINTLOCK)
		||
		/* or greased */
		(ammo->greased)
		||
		/* or panicked */
		(youagr && Panicking)
		)
		&&
		/* at a 1/7 chance */
		(*dx || *dy) && !rn2(7)
		) || ((
			/* Bad luck */
			!youagr && !magr->mpeaceful && couldsee(magr->mx,magr->my)
			&& OffensiveLuck && u.uluck > 0
			&& rn2(20) < u.uluck
			) || (!youagr && mon_resistance(magr, FUMBLING) && !rn2(20))
		))
		) {
		boolean slipok = TRUE;
		/* misfires */
		if (fired) {
			if (youagr)
				Your("weapon misfires!");
			else if (canseemon(magr) && flags.verbose)
				pline("%s misfires!", Monnam(magr));
		}
		/* slips */
		else {
			/* only greased items and proper throwing weapons can slip */
			/* only slip if it's greased or meant to be thrown */
			if (ammo->greased || throwing_weapon(ammo)) {
				/* BUG: this message is grammatically incorrect if obj has
				a plural name; greased gloves or boots for instance. */
				if (youagr)
					pline("%s as you throw it!", Tobjnam(ammo, "slip"));
				else if (canseemon(magr) && flags.verbose)
					pline("%s as %s throws it!", Tobjnam(ammo, "slip"), mon_nam(magr));
			}
			else {
				/* don't slip */
				slipok = FALSE;
			}
		}
		if (slipok) {
			/* new direction */
			*dx = rn2(3) - 1;
			*dy = rn2(3) - 1;
			if (!*dx && !*dy) {
				*dz = 1;
			}
			impaired = TRUE;
		}
	}
	/* you might be too weak to throw it */
	if (youagr &&
		(u.dx || u.dy || (u.dz < 1)) &&
		calc_capacity((int)ammo->owt) > SLT_ENCUMBER &&
		(*hp(magr) < (Upolyd ? 5 : 10) && *hp(magr) != *hpmax(magr)) &&
		ammo->owt > (*hp(magr) * 2) &&
		!Weightless) {
		You("have so little stamina, %s drops from your grasp.",
			the(xname(ammo)));
		exercise(A_CON, FALSE);
		*dx = *dy = 0;
		*dz = 1;
	}
	/* check other sources of impairment */
	if (magr) {
		if (youagr)
			impaired |= (Confusion || Stunned || Blind || Hallucination || Fumbling);
		else
			impaired |= (magr->mconf || magr->mstun || magr->mblinded);
	}

	return impaired;
}

/* 
 * onlinetohit()
 * 
 * returns TRUE if magr has a clear line of fire to (tarx,tary)
 * 
 * if called with SAFE, tries not to hit friendlies
 * if called with mdef and stoponhit, returns FALSE if a creature other than mdef will take the hit
 */
boolean
m_online(magr, mdef, tarx, tary, safe, stoponhit)
struct monst * magr;
struct monst * mdef;
int tarx;
int tary;
boolean safe;
boolean stoponhit;
{
	boolean youagr = (magr == &youmonst);
	struct permonst * pa = youagr ? youracedata : magr->data;

	/* First -- target must be on direct line with magr */
	if (!online2(x(magr), y(magr), tarx, tary))
		return FALSE;

	/* Second -- the points cannot be identical */
	if (x(magr) == tarx && y(magr) == tary)
		return FALSE;

	/* Third -- clear path; can cheat by using couldsee() if player is target or targeter */
	if ((youagr || (tarx == u.ux && tary == u.uy)) &&
		(!couldsee(x(magr), y(magr))))
		return FALSE;
	else if (!(clear_path(x(magr), y(magr), tarx, tary)))
		return FALSE;
	
	/* at this point, yes, it is on a line */

	if (safe || stoponhit) {
		/* try not to hit friendlies */
		int dx = sgn(tarx - x(magr)),
			dy = sgn(tary - y(magr));
		int x = x(magr);
		int y = y(magr);
		int range = BOLT_LIM; /* arbitrary */
		struct monst * mtmp;
		boolean mtmp_yourteam;

		/* Check for creatures in the line of fire. */
		while(--range > 0)
		{
			x += dx;
			y += dy;
			if (!isok(x, y))
				break;

			/* monsters don't hit things of equal tameness (if trying to be safe) */
			mtmp = creature_at(x, y);	/* also includes player */
			if (mtmp)
			{
				mtmp_yourteam = (mtmp == &youmonst) || (mtmp->mtame);
				/* maybe we don't need to check beyond first target hit */
				if (stoponhit) {
					if (mdef && mtmp != mdef)
						return FALSE;
					else
						return TRUE;
				}
				/* Don't hit friendlies */
				if (safe && (
					(mtmp_yourteam && magr->mtame) ||
					(always_peaceful(mtmp->data) && magr->mtame) ||
					(!mtmp_yourteam && !magr->mtame)))
					return FALSE;
			}

		}
	}
	/* made it through, we're good to go */
	return TRUE;
}

/* 
 * m_insplash()
 * 
 * returns TRUE if magr can catch (tarx,tary) in a splash
 * 
 * if called with SAFE, tries not to hit friendlies
 */
boolean
m_insplash(magr, mdef, tarx, tary, safe)
struct monst * magr;
struct monst * mdef;
int tarx;
int tary;
boolean safe;
{
	boolean youagr = (magr == &youmonst);
	struct permonst * pa = youagr ? youracedata : magr->data;
	int dx = sgn(tarx - x(magr));
	int dy = sgn(tary - y(magr));

	/* First -- target must be within 2 squares of magr */
	if (distmin(x(magr), y(magr), tarx, tary) > 2)
		return FALSE;

	/* Second -- the points cannot be identical */
	if (!dx && !dy)
		return FALSE;

	/* Third -- clear path; can cheat by using couldsee() if player is target or targeter */
	if ((youagr || (tarx == u.ux && tary == u.uy)) &&
		(!couldsee(x(magr), y(magr))))
		return FALSE;
	else if (!(clear_path(x(magr), y(magr), tarx, tary)))
		return FALSE;
	
	if(safe){
		int i, j;
		int x = x(magr)+dx;
		int y = y(magr)+dy;
		struct monst *targ;
		for (i = -1; i <= 1; i++)
		for (j = -1; j <= 1; j++)
		if (isok(x + i, y + j) && ((!i && dx) || (!j && dy) || ((!dx || i == dx) & (!dy || j == dy))) && ((ZAP_POS(levl[x][y].typ) || distmin(x - dx, y - dy, x + i, y + j) == 1) || ZAP_POS(levl[x - dx + i][y - dy + j].typ))){ // it looks strange, but it works
			targ = m_at(x + i,y + j);
			if(targ && magr->mpeaceful == targ->mpeaceful)
				return FALSE;
			if(magr->mpeaceful && u.ux == x + i && u.uy == y + j)
				return FALSE;
		}
	}
	/* made it through, we're good to go */
	return TRUE;
}

/*
 * xbreathey() 
 * 
 * magr is breathing at (tarx, tary)
 * 
 */
boolean
xbreathey(magr, attk, tarx, tary)
struct monst * magr;
struct attack * attk;
int tarx;
int tary;
{
	boolean youagr = (magr == &youmonst);
	struct permonst * pa = youagr ? youracedata : magr->data;
	struct zapdata zapdata;
	int typ = attk->adtyp;
	int mult = 1;
	static const int chromatic_dragon_breaths[] = { AD_FIRE, AD_COLD, AD_ELEC, AD_DRST, AD_DISN, AD_ACID };
	static const int platinum_dragon_breaths[] = { AD_FIRE, AD_DISN, AD_SLEE, AD_ELEC };
	static const int random_breaths[] = { AD_MAGM, AD_FIRE, AD_COLD, AD_SLEE, AD_DISN, AD_ELEC, AD_DRST, AD_ACID };
	int multi_typs[6];
	int multi_n = 1;
	int multi_idx;
	int sx, sy;
	int dx, dy, dz;
	int range;
	boolean jacket = youagr ? Straitjacketed : straitjacketed_mon(magr);

	if (tarx || tary) {
		dx = sgn(tarx - x(magr));
		dy = sgn(tary - y(magr));
		dz = 0;
	}
	else if (youagr) {
		dx = u.dx;
		dy = u.dy;
		dz = u.dz;
	}
	else {
		return FALSE;
	}

	/* Halfdragon breath attack */
	if (typ == AD_HDRG) {
		if (youagr && Race_if(PM_HALF_DRAGON))
			typ = flags.HDbreath;
		else if (is_half_dragon(pa))
			typ = magr->mvar_hdBreath;
		else
			typ = AD_COLD;

		if (typ == AD_SLEE)
			mult = 4;	/* increased duration */
	}

	/* Random breath attacks */
	multi_typs[0] = typ;
	if (typ == AD_RBRE) {
		if (pa->mtyp == PM_CHROMATIC_DRAGON) {
			/* all six heads fire in a random order */
			multi_n = SIZE(chromatic_dragon_breaths);
			for (multi_idx = 0; multi_idx < multi_n; multi_idx++)
				multi_typs[multi_idx] = chromatic_dragon_breaths[multi_idx];
			for (multi_idx = multi_n - 1; multi_idx > 0; multi_idx--) {
				int swap = rn2(multi_idx + 1);
				int tmp = multi_typs[multi_idx];
				multi_typs[multi_idx] = multi_typs[swap];
				multi_typs[swap] = tmp;
			}
		} else if (pa->mtyp == PM_PLATINUM_DRAGON) {
			multi_typs[0] = platinum_dragon_breaths[rn2(SIZE(platinum_dragon_breaths))];
		} else {
			multi_typs[0] = random_breaths[rn2(SIZE(random_breaths))];
		}
		typ = multi_typs[0];
	}
	/* if cancelled, (or the player is strangled) can't use breath attack */
	if (youagr ? Strangled_cant_speak : magr->mcan) {
		if (youagr) {
			You_cant("breathe.  Sorry.");
			return FALSE;	/* took no time */
		}
		else if (flags.soundok) {
			if (canseemon(magr))
				pline("%s coughs.", Monnam(magr));
			else
				You_hear("a cough.");
			return TRUE;	/* did take time */
		}
	}

	/* player uses Pw to breathe instead of having a cooldown */
	if (youagr) {
		if (u.uen < 15) {
			You("don't have enough energy to breathe!");
			return(0);
		}
		losepw(15);
		flags.botl = 1;
	}
	
	/* message */
	if (youagr || canseemon(magr)) {
		if (multi_n > 1) {
			if (jacket) {
				if (youagr)
					Your("straitjacket prevents you from taking a deep breath!");
				else
					pline("%s seems to be having trouble breathing.", Monnam(magr));
			}
			pline("%s breathe%s all colors!",
				youagr ? "You" : Monnam(magr),
				youagr ? "" : "s");
		} else {
			char * bofp = flash_type(typ, ZAP_BREATH);
			char * p = strstri(bofp, " of ");

			if (p) {
				p += 4;
				if (!*p) p = NULL;
			}

			/* some breaths sound better as "a noun of x" */
			if (typ == AD_DISN || typ == AD_BLUD)
				p = NULL;

			if (jacket) {
				if (youagr)
					Your("straitjacket prevents you from taking a deep breath!");
				else
					pline("%s seems to be having trouble breathing.", Monnam(magr));
			}
			pline("%s breathe%s %s!",
				youagr ? "You" : Monnam(magr),
				youagr ? "" : "s",
				p ? p : an(bofp)
				);
		}
	}

	for (multi_idx = 0; multi_idx < multi_n; multi_idx++) {
	typ = multi_typs[multi_idx];
	sx = x(magr);
	sy = y(magr);
	if (multi_n > 1) {
		int xadj = 0, yadj = 0;
		if (dy == 0)       yadj = d(1,3)-2 + d(1,3)-2;
		else if (dx == 0)  xadj = d(1,3)-2 + d(1,3)-2;
		else if (dx == dy) { int dd = d(1,3)-2 + d(1,3)-2; xadj = dd; yadj = -1*dd; }
		else               { int dd = d(1,3)-2 + d(1,3)-2; xadj = yadj = dd; }
		if (isok(x(magr)+xadj, y(magr)+yadj) &&
		    ACCESSIBLE(levl[x(magr)+xadj][y(magr)+yadj].typ) &&
		    clear_path(x(magr), y(magr), x(magr)+xadj, y(magr)+yadj)) {
			sx = x(magr)+xadj;
			sy = y(magr)+yadj;
		}
	}
	/* set up zapdata */
	basiczap(&zapdata, typ, ZAP_BREATH, 0);

	/* set dragonbreath if applicable*/
	if ((is_true_dragon(pa) ||
	     (youagr && Race_if(PM_HALF_DRAGON) && u.ulevel >= 14) ||
	     (is_half_dragon(pa) && pa->mlevel >= 14))
	    && typ != AD_DISN)
		zapdata.unreflectable = ZAP_REFL_ADVANCED;

	/* modify type and set range */
	if (attk->aatyp == AT_BRSH){
		zapdata.unreflectable = ZAP_REFL_NEVER;
		zapdata.splashing = TRUE;
		zapdata.affects_floor = FALSE;
		zapdata.no_bounce = TRUE;
		zapdata.directly_hits = FALSE;
		range = 1;
	}
	/* default range */
	else 
		range = jacket ? rn1(3, 3) : rn1(7, 7);

	/* green dragon breath leaves clouds */
	if ((is_true_dragon(pa) ||
	     (youagr && Race_if(PM_HALF_DRAGON) && u.ulevel >= 14) ||
	     (is_half_dragon(pa) && pa->mlevel >= 14))
	    && typ == AD_DRST)
		zapdata.leaves_clouds = TRUE;

	/* set damage */
	zapdata.damn = attk->damn + min(MAX_BONUS_DICE, (mlev(magr) / 3));
	zapdata.damd = (attk->damd ? attk->damd : 6) * mult;

	/* handled in dobreathe for the player */
	if (is_half_dragon(pa) && typ == AD_FIRE && pa->mlevel >= 14)
		zapdata.damn += 2;
	
	if (pa->mlet == S_DRAGON && magr->mtame && Dragon_trainer) {
		zapdata.damn += 2;
	}

	if(jacket){
		zapdata.damn = zapdata.damn/2+1;
		zapdata.damd = zapdata.damd/2+1;
	}

	zap(magr, sx, sy, dx, dy, range, &zapdata);
	} /* end multi-breath loop */

	/* breath runs out sometimes. */ 
	if (!youagr) {
		if (!rn2(3))
			magr->mspec_used = 10 + rn2(20);

		/* if the player was targeted with sleep, greater cooldown */
		if ((tarx == u.ux && tary == u.uy) && typ == AD_SLEE && !Sleep_resistance)
			magr->mspec_used += rnd(20);
	}

	/* this took time */
	return TRUE;
}

/* 
 * xspity() 
 * 
 * magr is spitting at (tarx, tary)
 *
 * TODO: make 'f'ire use this function
 */
boolean
xspity(magr, attk, tarx, tary)
struct monst * magr;
struct attack * attk;
int tarx;
int tary;
{
	struct obj * otmp;
	boolean youagr = (magr == &youmonst);
	struct permonst * pa = youagr ? youracedata : magr->data;
	int typ = attk->adtyp;
	int dx, dy, dz;

	if (tarx || tary) {
		dx = sgn(tarx - x(magr));
		dy = sgn(tary - y(magr));
		dz = 0;
	}
	else if (youagr) {
		dx = u.dx;
		dy = u.dy;
		dz = u.dz;
	}
	else {
		return FALSE;
	}

	/* cancelled monsters can't spit */
	if (!youagr && magr->mcan) {
		/* except for Zeta metroids, which uncancel themselves */
		/* Note: this is another case of monsters randomly becoming cancelled */
		if (magr->mtyp == PM_ZETA_METROID) //|| mtmp->mtyp==PM_CRAZY_CHEMIST) 
			set_mcan(magr, FALSE);
		else {
			if (flags.soundok)
				pline("A dry rattle comes from %s throat.",
				s_suffix(mon_nam(magr)));
			return TRUE;	/* took time */
		}
	}

	/* get otmp to spit */
	switch (typ) {
	case AD_WEBS:
		if (!youagr)
			magr->mspec_used = d(2, 6);
		otmp = mksobj(BALL_OF_WEBBING, NO_MKOBJ_FLAGS);
		break;
	case AD_BLND:
	case AD_DRST:
		otmp = mksobj(BLINDING_VENOM, NO_MKOBJ_FLAGS);
		break;
	default:
		impossible("bad attack type in xspity (%d)", typ);
		/* fall through to acid venom */
	case AD_ACID:
		otmp = mksobj(ACID_VENOM, NO_MKOBJ_FLAGS);
		if (attk->damn && attk->damd)
			otmp->ovar1_projectileSkill = d(attk->damn, attk->damd);
		break;
	}

	/* message */
	if (youagr) {
		You("spit %s!", typ == AD_WEBS ? "webbing" : "venom");
	}
	else if (canseemon(magr)) {
		pline("%s spits %s!", Monnam(magr), typ == AD_WEBS ? "webbing" : "venom");
	}
	/* there is an old convention to set spe to 1 to indicate that the venom/webbing is yours -- not sure if still needed */
	if (youagr)
		otmp->spe = 1;
	/* shoot otmp */
	projectile(magr, otmp, (void *)0, HMON_PROJECTILE|HMON_FIRED,
		x(magr), y(magr), dx, dy, dz,
		BOLT_LIM, TRUE, youagr, FALSE);

	/* interrupt player if they were targetted */
	if (tarx == u.ux && tary == u.uy)
		nomul(0, NULL);

	/* this took time */
	return TRUE;
}

/* 
 * xfirey()
 *
 * magr is inherently shooting at (tarx, tary)
 */
boolean
xfirey(magr, attk, tarx, tary, n)		/* monster fires arrows at you */
struct monst * magr;
struct attack * attk;
int tarx;
int tary;
int n;	/* number to try to fire */
{
	struct obj * qvr = (struct obj *)0;				/* quiver of projectiles to use */
	boolean youagr = (magr == &youmonst);
	struct permonst * pa = youagr ? youracedata : magr->data;
	int typ = attk->adtyp;
	boolean volley = FALSE;
	int rngmod = 0;
	boolean portal_projectile = FALSE;		/* if TRUE, teleports projectile directly to target */
	boolean from_pack = FALSE;
	int ammo_type;
	int dx, dy, dz;

	if (tarx || tary) {
		dx = sgn(tarx - x(magr));
		dy = sgn(tary - y(magr));
		dz = 0;
	}
	else if (youagr) {
		dx = u.dx;
		dy = u.dy;
		dz = u.dz;
	}
	else {
		return FALSE;
	}

	switch (typ) {
	case AD_SHDW:
		/* special: do not fire at warded squares */
		if (!youagr && onscary(tarx, tary, magr)) return FALSE; //Warded; did not fire
		ammo_type = SPIKE;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		set_material_gm(qvr, SHADOWSTEEL);
		qvr->improved_mat = TRUE;
		qvr->quan = 1;
		qvr->spe = 8;
		qvr->opoisoned = (OPOISON_BASIC | OPOISON_BLIND);
		add_oprop(qvr, OPROP_PHSEW);
		portal_projectile = TRUE;
		/* also webs target hit. done in the function. */
		break;
	case AD_PEST:
		ammo_type = ARROW;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		qvr->quan = 1;
		qvr->spe = d(7, 8) + 1; //same as touch
		qvr->opoisoned = OPOISON_FILTH;
		add_oprop(qvr, OPROP_PHSEW);
		portal_projectile = TRUE;
		break;
	case AD_PLYS:
		ammo_type = SPIKE;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		set_material_gm(qvr, BONE);
		qvr->quan = 1;
		qvr->opoisoned = (OPOISON_PARAL);
		break;
	case AD_POSN:
		ammo_type = SPIKE;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		set_material_gm(qvr, BONE);
		qvr->quan = 1;
		qvr->opoisoned = !rn2(20) ? OPOISON_FILTH : OPOISON_BASIC;
		break;
	case AD_SOLR:
		ammo_type = SILVER_ARROW;
		qvr = mksobj(ammo_type, NO_MKOBJ_FLAGS);
		qvr->blessed = 1;
		qvr->quan = 1;
		qvr->spe = 7;
		add_oprop(qvr, OPROP_PHSEW);
		//portal_projectile = TRUE;
		rngmod = 1000; /* Fly until it strikes something */
		break;
	case AD_SURY:
		ammo_type = SILVER_ARROW;
		qvr = mksobj(ammo_type, NO_MKOBJ_FLAGS);
		// qvr->oartifact = ART_ARROW_OF_SLAYING;
		qvr->blessed = 1;
		qvr->quan = 1;
		qvr->spe = 7 + 50; //Arrows of slaying actually just get +50 damage anyway :/
		add_oprop(qvr, OPROP_PHSEW);
		//portal_projectile = TRUE;
		rngmod = 1000; /* Fly until it strikes something */
		break;
	case AD_SLVR:
		ammo_type = SILVER_ARROW;
		break;
	case AD_BALL:
		ammo_type = BALL;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		rngmod = 8;
		break;
	case AD_LOAD:
		ammo_type = LOADSTONE;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		qvr->cursed = 1;
		rngmod = 8;
		break;
	case AD_BLDR:
		ammo_type = BOULDER;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		rngmod = 8;
		break;
	case AD_VBLD:
		ammo_type = BALL;
		qvr = mksobj(ammo_type, MKOBJ_NOINIT);
		rngmod = 8;
		volley = TRUE;
		break;
	default:
		ammo_type = ARROW;
		break;
	}

	if (!qvr){
		/* quiver from inventory */
		for (qvr = (youagr ? invent : magr->minvent); qvr; qvr = qvr->nobj){
			if (qvr->otyp == ammo_type) break;
		}
		/* No ammo of the right type found, nothing happened, took no time */
		if (!qvr)
			return FALSE; 
		else {
			from_pack = TRUE;
			n = min(n, qvr->quan);
		}
	}
	else {
		/* create enough ammo */
		qvr->quan = n + 1;
	}

	/* if the player is using this function, tarx/tary don't exist, which is a problem for portal_projectile */
	if (youagr && portal_projectile && !(tarx || tary) && (dx || dy)) {
		struct monst * mdef;
		tarx = u.ux;
		tary = u.uy;
		while (TRUE){ //Exits via break, phase through walls.
			tarx += dx;
			tary += dy;
			if (isok(tarx, tary) && may_passwall(tarx, tary)) {
				mdef = m_at(tarx, tary);
				/* reveal/unreveal invisible monsters before tmp_at() */
				if (mdef && !canspotmon(mdef) && cansee(tarx, tary))
					map_invisible(tarx, tary);
				else if (!mdef && glyph_is_invisible(levl[tarx][tary].glyph)) {
					unmap_object(tarx, tary);
					newsym(tarx, tary);
				}
				if (mdef) break;
			}
			else break;
		}
	}

	/* print appropriate message */
	if (youagr || canseemon(magr)) {
		char buf[BUFSZ];
		if (n>1)	Sprintf(buf, " %d times", n);
		else		Strcpy(buf, "");
		pline("%s shoot%s%s!",
			(youagr ? "You" : Monnam(magr)),
			(youagr ? "" : "s"),
			(buf));
	}

	/* Fire the projectile(s) */
	while (n-- && qvr->quan > 0) {
		int sx = x(magr);
		int sy = y(magr);
		if (portal_projectile) {
			/* start the projectile adjacent to the target */
			sx = tarx-dx;
			sy = tary-dy;
			rngmod = BOLT_LIM - 1;
		}
		if (volley) {
			/* inaccurate */
			sx += (dx && !dy) ? 0 : (dx && dy) ? dx*!rn2(3) : (!dx && dy) ? rn2(3) - 1 : 0;
			sy += (dy && !dx) ? 0 : (dy && dx) ? dy*!rn2(3) : (!dy && dx) ? rn2(3) - 1 : 0;
			if (!isok(sx, sy)) {
				sx = x(magr);
				sy = y(magr);
			}
		}
		projectile(magr, qvr, (void *)0, HMON_PROJECTILE|HMON_FIRED,
			sx, sy, dx, dy, dz,
			BOLT_LIM+rngmod, !from_pack, youagr, FALSE);

		/* shadow bolts web the target hit */
		if (typ == AD_SHDW) {
			struct trap *ttmp2;
			if(!(ttmp2 = t_at(bhitpos.x, bhitpos.y)))
				ttmp2 = maketrap(bhitpos.x, bhitpos.y, WEB);
			if (ttmp2 && ttmp2->ttyp == WEB) {
				if (bhitpos.x == u.ux && bhitpos.y == u.uy && ttmp2 && ttmp2->ttyp == WEB) {
					pline_The("webbing sticks to you. You're caught!");
					dotrap(ttmp2, NOWEBMSG);
#ifdef STEED
					if (u.usteed && u.utrap) {
						/* you, not steed, are trapped */
						dismount_steed(DISMOUNT_FELL);
					}
#endif
				}
				else {
					struct monst * mdef = m_at(bhitpos.x, bhitpos.y);
					if (mdef)
						mintrap(mdef);
				}
			}
		}
	}
	if (!from_pack) {
		delobj(qvr);
	}

	/* interrupt player if they were targetted */
	if (tarx == u.ux && tary == u.uy)
		nomul(0, NULL);
	/* this took time */
	return TRUE;
}

/* A monster fires a raygun at mdef, using the cheapest setting that would affect it. Returns FALSE if it didn't fire,
 * which is more likely if mdef has reflection. */
STATIC_OVL boolean
mfire_raygun(struct monst *magr, struct monst *mdef, struct obj *raygun, int dx, int dy)
{
	struct zapdata zapdata = { 0 };

	if (!raygun_can_affect(raygun, mdef))
		return FALSE;
	if ((mdef == &youmonst ? Reflecting : mon_resistance(mdef, REFLECTING)) && rn2(2))
		return FALSE;

	raygun->altmode = useful_raygun_mode(mdef);
	raygun->ovar1_charges -= raygun_cost(raygun->altmode);
	if (canseemon(magr))
		pline("%s fires %s!", Monnam(magr), an(xname(raygun)));
	basiczap(&zapdata, raygun->altmode, ZAP_RAYGUN, 6);
	zap(magr, x(magr), y(magr), dx, dy, objects[raygun->otyp].oc_range, &zapdata);
	return TRUE;
}

/* mdofire()
 *
 * Monster attepts a ranged weapon attack against either the player or a monster
 *
 * Includes guns, blasters, thrown and fired objects
 * NOT polearms.
 */ 
boolean
mdofire(magr, mdef, tarx, tary)
struct monst * magr;
struct monst * mdef;
int tarx;
int tary;
{
	boolean youdef = (mdef && mdef == &youmonst);
	struct obj * thrownobj;
	struct obj * launcher;
	int x = x(magr);
	int y = y(magr);
	int multishot;
	const char *onm;
	boolean mass_pistol = FALSE;
	int result = 0;

	/* AI: If target is you and you are coming toward the monster, the monster
	 * should try to soften you up with missiles.  If you are
	 * going away, you are probably hurt or running.  Give
	 * chase, but if you are getting too far away, throw.
	 * If we have already made a ranged attack this turn, we aren't chasing. Throw.
	 */
	if (youdef && (distmin(u.ux, u.uy, x, y) > distmin(u.ux0, u.uy0, x, y)) &&
		rn2(BOLT_LIM - distmin(x, y, tarx, tary)) && mon_ranged_gazeonly)
		return FALSE;	/* choose not to attack */
	/* Select ranged weapon to throw -- polearm, blaster, ammo, throwable */
	thrownobj = select_rwep(magr);
	if (!thrownobj)
		return FALSE;	/* didn't find an appropriate object */
	/* polearms are handled in xattacky as melee attacks -- if we got here, we were too far away to use it. */
	if (is_pole(thrownobj)) {
		return FALSE;
	}
	/* If we picked a blaster, we may need to wield it */
	if (is_blaster(thrownobj) && thrownobj != MON_WEP(magr) && thrownobj != MON_SWEP(magr)) {
		if (magr->weapon_check != NO_WEAPON_WANTED) {
			magr->weapon_check = NEED_RANGED_WEAPON;
			if (mon_wield_item(magr)) {
				/* that took time */
				return TRUE;
			}
		}
	}

	/* If we picked a blaster, or ammo for a wielded launcher, fire all */
	if ((MON_WEP(magr)  && ((ammo_and_launcher(thrownobj, MON_WEP(magr) )) || (MON_WEP(magr)  == thrownobj && is_blaster(thrownobj)))) ||
		(MON_SWEP(magr) && ((ammo_and_launcher(thrownobj, MON_SWEP(magr))) || (MON_SWEP(magr) == thrownobj && is_blaster(thrownobj))))
		)
	{
		int hand;
		/* do mainhand, then offhand */
		for (hand = 0; hand < 2; hand++) {
			/* we need to get thrownobj again on the 2nd hand -- what if had we used up our last arrow? */
			if (hand == 1) thrownobj = select_rwep(magr);
			launcher = (!hand ? MON_WEP(magr) : MON_SWEP(magr));
			if (!launcher || !((ammo_and_launcher(thrownobj, launcher)) || is_blaster(launcher)))
				continue;

			if (is_blaster(launcher)) {
				/* blasters need to generate their ammo on the fly */
				struct obj * ammo;

				/* do we have enough charge to fire? */
				if (!launcher->ovar1_charges) {
					/* nothing happens */
					magr->weapon_check = NEED_WEAPON;	/* magr figures out it needs new weapons */
				}
				else {
					switch (launcher->otyp) {
					case CUTTING_LASER:
					case HAND_BLASTER:
					case ARM_BLASTER:
					case MASS_SHADOW_PISTOL:
					case CARCOSAN_STING:
						ammo = blaster_ammo(launcher);
						/* no special changes required */
						break;
					case RAYGUN:
						ammo = (struct obj *)0;
						if (mdef && mfire_raygun(magr, mdef, launcher, sgn(tarx - x), sgn(tary - y)))
							result |= MM_HIT;
						break;
					default:
						ammo = (struct obj *)0;
						impossible("Unhandled blaster %d!", launcher->otyp);
						break;
					}
					if (ammo) {
						result |= mthrow(magr, ammo, launcher, tarx, tary, TRUE);
						/* and now delete ammo, which was generated from a blaster */
						obfree(ammo, 0);
					}
				}
			}
			else if (ammo_and_launcher(thrownobj, launcher)) {
				if (shoots_spread(launcher) && avoids_friendly_fire(magr, ranged_conflicted(magr))
					&& spread_endangers_friends(magr, sgn(tarx - x), sgn(tary - y))
				)
					continue;
				/* simply fire from the launcher */
				result |= mthrow(magr, thrownobj, launcher, tarx, tary, FALSE);
			}
		}
	}
	/* Otherwise, we will throw thrownobj -- if it's not an arrow/bolt/bullet etc, which are dumb to throw */
	else if (!is_ammo(thrownobj) || thrownobj->oclass == GEM_CLASS || is_grenade(thrownobj))
	{
		result |= mthrow(magr, thrownobj, (struct obj *)0, tarx, tary, FALSE);
	}
	return (result > 0);
}

/* mthrow()
 *
 * Monster attepts a ranged weapon attack against either the player or a monster
 * Monster's equivalent to uthrow(), which is to say generally the same but without a lot of player interaction
 *
 * Actually returns MM_HIT/MISS etc markers.
 */
int
mthrow(magr, ammo, launcher, tarx, tary, forcedestroy)
struct monst * magr;
struct obj * ammo;
struct obj * launcher;
int tarx;
int tary;
boolean forcedestroy;
{
	int result;
	int multishot;
	int hurtle_dist = 0;	/* not used at the moment, but needed for range calculation */
	int odx, ody;

	/* figure out dx and dy */
	odx = sgn(tarx - x(magr));
	ody = sgn(tary - y(magr));

	/* get multishot calculation */
	multishot = calc_multishot(magr, ammo, launcher, 999);
	int nfired = multishot;	/* total projectiles, not trigger pulls */
	if (shoots_spread(launcher)) {
		multishot = (int) min((long) multishot, (ammo->quan + SPREAD_BARRELS - 1) / SPREAD_BARRELS);
		nfired = (int) min((long) multishot * SPREAD_BARRELS, ammo->quan);
	}

	m_shot.s = (launcher) ? TRUE : FALSE;
	m_shot.o = ammo->otyp;
	m_shot.n = multishot;
	m_shot.x = ammo;

	/* message (TODO: check if working correctly) */
	if (canseemon(magr)) {
		char onmbuf[BUFSZ];
		const char * onm;

		if (nfired > 1) {
			/* "N arrows"; nfired > 1 implies otmp->quan > 1, so
			xname()'s result will already be pluralized */
			Sprintf(onmbuf, "%d %s", nfired, xname(ammo));
			onm = onmbuf;
		}
		else {
			/* "an arrow" */
			onm = singular(ammo, xname);
			onm = obj_is_pname(ammo) ? the(onm) : an(onm);
		}
		pline("%s %s %s!", Monnam(magr),
			m_shot.s ? is_bullet(ammo) ? "fires" : "shoots" : "throws",
			onm);
	}
	else {
		m_shot.o = STRANGE_OBJECT;	/* don't give multishot feedback */
	}

	/* get range calculation */
	int range = calc_range(magr, ammo, launcher, &hurtle_dist);

	/* call projectile() to shoot n times */
	for (m_shot.i = 1; m_shot.x && m_shot.i <= m_shot.n; m_shot.i++) {
		int dx = odx, dy = ody, dz = 0;
		/* a shooter killed by an earlier shot (whose inventory has been dropped) stops firing */
		if (DEADMONSTER(magr))
			break;
		if (shoots_spread(launcher)) {
			result = shoot_spread(magr, m_shot.x, launcher, dx, dy, dz, range, forcedestroy);
			continue;
		}
		boolean impaired = misthrow(magr, m_shot.x, launcher, m_shot.s, &dx, &dy, &dz);
		/* note: we actually don't care if the projectile hit anything */
		result = projectile(magr, m_shot.x, launcher, HMON_PROJECTILE|(m_shot.s ? HMON_PROJECTILE|HMON_FIRED : 0),
			x(magr), y(magr), dx, dy, dz, range, forcedestroy, FALSE, impaired);
		/* monsters don't hurtle like the player does at the moment */
	}

	/* end */
	m_shot.n = m_shot.i = 0;
	m_shot.o = STRANGE_OBJECT;
	m_shot.s = FALSE;
	m_shot.x = (struct obj *)0;
	return result;
}

/* Return TRUE if thrownobj, launched from launcher (null if none), is aerodynamic enough to be blown about by wind. */
STATIC_OVL boolean
aerodynamic_projectile(struct obj * thrownobj, struct obj * launcher)
{
	if (thrownobj->otyp == LASER_BEAM || thrownobj->otyp == BLASTER_BOLT || thrownobj->otyp == HEAVY_BLASTER_BOLT
		|| thrownobj->otyp == CARCOSAN_BOLT || thrownobj->otyp == BULLET
	)
		return FALSE;
	if (launcher && (launcher->otyp == SLING || launcher->otyp == GRENADE_LAUNCHER))
		return FALSE;
	return TRUE;
}

/* wheel_bounce_target()
 *
 * After a spinning breaking wheel hits mdef at (bhitx, bhity), find a
 * valid second target to bounce toward.  Checks all 8 directions except
 * straight back toward the thrower (-cur_dx, -cur_dy).  Skips the player,
 * the original target, peaceful monsters, tame monsters, and nonthreat
 * monsters.  Counts all valid targets and picks one at random.
 * Returns TRUE and sets *new_dx/*new_dy if a target was found.
 */
STATIC_OVL boolean
wheel_bounce_target(struct monst *mdef, int bhitx, int bhity,
    int cur_dx, int cur_dy, int *new_dx, int *new_dy)
{
    int i, x, y;
    int candidates[8];
    int ncan = 0;

    for (i = 0; i < 8; i++) {
        int ddx = xdir[i];
        int ddy = ydir[i];

        /* skip the direction straight back toward the thrower */
        if (ddx == -cur_dx && ddy == -cur_dy)
            continue;

        /* scan along this direction for the first creature or obstacle */
        x = bhitx + ddx;
        y = bhity + ddy;
        while (isok(x, y) && ZAP_POS(levl[x][y].typ) && !closed_door(x, y)) {
            struct monst *mtmp = m_u_at(x, y);
            if (mtmp) {
                /* first creature found: add as candidate only if hostile */
                if (mtmp != &youmonst
                    && mtmp != mdef
                    && !mtmp->mpeaceful
                    && !nonthreat(mtmp)
                ) {
                    candidates[ncan++] = i;
                }
                break;  /* stop scanning this direction regardless */
            }
            x += ddx;
            y += ddy;
        }
    }

    if (ncan == 0)
        return FALSE;

    int chosen = candidates[rn2(ncan)];
    *new_dx = xdir[chosen];
    *new_dy = ydir[chosen];
    return TRUE;
}

/* return_ammo()
 *
 * returns arg (obj) to player's inventory
 */
void
return_ammo(arg, timeout)
genericptr_t arg;
long timeout;
{
	struct obj *ammo = (struct obj *) arg;

	/* free it from where it is */
	obj_extract_self(ammo);

	if (isok(ammo->ox, ammo->oy))
		newsym(ammo->ox, ammo->oy);

	/* return to the player's inventory */
	(void)hold_another_object(ammo, u.uswallow ?
		"Oops!  %s out of your reach!" :
		(Weightless ||
		Is_waterlevel(&u.uz) ||
		levl[u.ux][u.uy].typ < IRONBARS ||
		levl[u.ux][u.uy].typ >= ICE) ?
		"Oops!  %s away from you!" :
		"Oops!  %s to the floor!",
		The(aobjnam(ammo,
		Weightless || u.uinwater ?
		"slip" : "drop")),
		(const char *)0);

	return;
}
