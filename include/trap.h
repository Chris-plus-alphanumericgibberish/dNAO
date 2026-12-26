/*	SCCS Id: @(#)trap.h	3.4	2000/08/30	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

/* note for 3.1.0 and later: no longer manipulated by 'makedefs' */

#ifndef TRAP_H
#define TRAP_H

#include "traptype.h"

struct trap_link;
struct ls_t;
struct timer;

struct trap {
	struct trap *ntrap;
	xchar tx,ty;
	d_level dst;	/* destination for portals */
	coord launch;
	Bitfield(ttyp,6);
	Bitfield(tseen,1);
	Bitfield(once,1);
	Bitfield(madeby_u,1); /* So monsters may take offence when you trap
				 them.	Recognizing who made the trap isn't
				 completely unreasonable, everybody has
				 their own style.  This flag is also needed
				 when you untrap a monster.  It would be too
				 easy to make a monster peaceful if you could
				 set a trap for it and then untrap it. */
	Bitfield(special,1);
	Bitfield(pure_effector,1);	/* not set off by being stepped on */
	Bitfield(blocked,1);	/* light beam whose square was filled at its last check */
	Bitfield(enhanced,1);	/* has enhanced effects, such as extra damage */
	
	union { /* extra data for specific traps */
		/* rolling boulder */
		short launch_otyp;	/* type of object to be triggered (unused) */
		coord launch2;	/* secondary launch point (for boulders) */
		/* statue */
		unsigned int statueid;	/* object id of original statue trap on square to activate, or of a sarcophagus trap's sarcophagus */
		/* gas trap */
		struct {
			short fuse;		/* turns until volatile gas explodes; other gases last a little longer */
			unsigned short gas_type;	/* GAS_ constant */
		};
	};
	struct obj* ammo;	/* stored ammo */
	schar shotdx, shotdy;	/* direction it fires, or releases gas or snakes in; 0,0 is its own square */
	struct trap_link *links;
	struct ls_t *light;
	struct timer *timed;
};

/* one trap's membership in one linked trap */
struct trap_link {
	struct trap_link *next_for_trap;
	struct trap_link *next_in_set;
	struct trap *trap;
	struct linked_trap *set;
	boolean is_trigger;
	int position;		/* trap's place in the saved chain; only used while restoring */
};

/* when a linked trap's effectors go off after one of its triggers does */
struct trap_timing {
	int initial_delay;	/* turns until they first go off; 0 is at once, but if continuous 0 and 1 both yield a 1-turn delay */
	int repeats;		/* times they go off again after that */
	int repeat_delay;	/* turns between repeats; 0 is all at once */
	int delay_sound;	/* DELAY_SOUND_* for the initial delay */
	boolean continuous;	/* needs no trigger; starts over with the initial delay after the last repeat */
};

/* linked trap delay sounds */
#define DELAY_SOUND_GRINDING	0
#define DELAY_SOUND_HISSING	1
#define DELAY_SOUND_GROANING	2

/* a set of traps where any trigger going off sets off all of the effectors */
struct linked_trap {
	struct linked_trap *nlink;
	int type;
	struct trap_link *triggers;
	struct trap_link *effectors;
	struct trap_timing timing;
	int repeat;		/* repeats so far of the current activation */
	long last_fired;	/* turn that its effectors last went off */
	struct timer *timed;	/* running if it is waiting to go off */
	int primed;		/* number of traps that may be about to set this off */
	Bitfield(firing,1);
};

/* linked trap types */
#define LINK_VOLLEY	1	/* arrow and dart traps all shoot at once */
#define LINK_GAS	2	/* gas traps all release their gas */
#define LINK_WEAPON	3	/* weapon traps all strike */
#define LINK_BOULDER	4	/* rolling boulder traps all launch their boulders */
#define LINK_AMBUSH	5	/* mummy and sarcophagus traps all raise their mummies, once */

/* linked traps that a trap may be about to set off */
struct primed_links {
	d_level uz;
	int nsets;
	struct primed_set {
		struct linked_trap *set;
		int reasons;
	} *sets;
};
#define PRIMED_BY_TRAP		0x1	/* triggered by the trap itself */
#define PRIMED_BY_SQUARE	0x2	/* triggered by another trap on its square */

/* outcomes of encountering a trap */
#define TRAP_ESCAPED		0
#define TRAP_NOT_SET_OFF	1	/* e.g. flew over it */
#define TRAP_SET_OFF		2

extern struct trap *ftrap;
#define newtrap()	(struct trap *) alloc(sizeof(struct trap))
#define dealloc_trap(trap) free((genericptr_t) (trap))

/* what vl to use */
#define trapv_launch(ttyp)	((ttyp) == ROLLING_BOULDER_TRAP)
#define trapv_statue(ttyp)	((ttyp) == STATUE_TRAP)

#define visible_portals(lev)	(In_neu(lev)\
		|| In_mordor_forest(lev)\
		|| Is_ford_level(lev)\
		|| In_mordor_fields(lev)\
		|| In_mordor_buildings(lev)\
	)

/* reasons for statue animation */
#define ANIMATE_NORMAL	0
#define ANIMATE_SHATTER 1
#define ANIMATE_SPELL	2

/* reasons for animate_statue's failure */
#define AS_OK		 0	/* didn't fail */
#define AS_NO_MON	 1	/* makemon failed */
#define AS_MON_IS_UNIQUE 2	/* statue monster is unique */

/* what a gas trap releases */
#define GAS_VOLATILE 0
#define GAS_STINKING 1
#define GAS_ACID 2
#define GAS_DRYING 3

//Flags for the water damage function.
#define WD_LETHE 0x1
#define WD_BLOOD 0x2

#endif /* TRAP_H */
