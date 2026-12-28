/*	SCCS Id: @(#)role.c	3.4	2003/01/08	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985-1999. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

/*** Table of all roles ***/
/* According to AD&D, HD for some classes (ex. Wizard) should be smaller
 * (4-sided for wizards).  But this is not AD&D, and using the AD&D
 * rule here produces an unplayable character.  Thus I have used a minimum
 * of an 10-sided hit die for everything.  Another AD&D change: wizards get
 * a minimum strength of 4 since without one you can't teleport or cast
 * spells. --KAA
 *
 * As the wizard has been updated (wizard patch 5 jun '96) their HD can be
 * brought closer into line with AD&D. This forces wizards to use magic more
 * and distance themselves from their attackers. --LSZ
 *
 * With the introduction of races, some hit points and energy
 * has been reallocated for each race.  The values assigned
 * to the roles has been reduced by the amount allocated to
 * humans.  --KMH
 *
 * God names use a leading underscore to flag goddesses.
 */
struct Role roles[] = {
{	{"Archeologist", 0}, {
	{"Digger",      0},
	{"Field Worker",0},
	{"Investigator",0},
	{"Exhumer",     0},
	{"Excavator",   0},
	{"Spelunker",   0},
	{"Speleologist",0},
	{"Collector",   0},
	{"Curator",     0} },
	GOD_QUETZALCOATL, GOD_CAMAXTLI, GOD_HUEHUETEOTL, /* Central American */
	GOD_HUEHUETEOTL,
	"Arc", "the College of Archeology", "the Tomb of the Toltec Kings",
	PM_ARCHEOLOGIST, NON_PM, NON_PM,
	PM_LORD_CARNARVON, PM_STUDENT, PM_MINION_OF_TEZCATLIPOCA,
	NON_PM, PM_HUMAN_MUMMY, S_SNAKE, S_MUMMY,
	ART_ITLACHIAYAQUE,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_DWARF|SA_GNOME|SA_CLOCKWORK|SA_VAMPIRE|SA_HALF_DRAGON|SA_FORMIAN|SA_SILVERMAN, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{   7, 10, 10,  7,  7,  7 },
	{  20, 20, 20, 10, 20, 10 },
	/* Init   Lower  Higher */
	{ 11, 0,  0, 8,  0, 2 },	/* Hit points */
	{  1, 0,  1, 0,  0, 1 },14,	/* Energy */
	/*init alignment
	    base penalty, 
	        healing penalty, 
	          shield penalty,
			     metal armor penalty,
				     stat,
						    favored spell,
						                         favored penalty*/
	10, 5, 0, 2, 10, A_INT, SPE_MAGIC_MAPPING,   -9
},
{	{"Anachrononaut", 0}, {
	{"Survivor",   0},
	{"Recruit",0},
	{"Insurgent",0},
	{"Trooper",     0},
	{"Rebel Leader",   0},
	{"Chrono Commandant",   0},
	{"Anachrononaut",0},
	{"Fatebreaker",   0},
	{"Hope of the Future",     0} },
	0, 0, 0, /* chosen randomly from among the other roles */
	0,
	"Ana", "the Last Redoubt", "Ground Zero",
	PM_ANACHRONONAUT, NON_PM, NON_PM,
	PM_SARA__THE_LAST_ORACLE, PM_TROOPER, NON_PM,
	NON_PM, NON_PM, NON_PM, NON_PM,
	ART_ANNULUS,
	SA_HUMAN|SA_DWARF|SA_ELF|SA_VAMPIRE|SA_HALF_DRAGON|SA_CLOCKWORK, ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  12, 10,  7, 10,  10,  7 },
	{  15, 17, 15, 12, 15, 15 },
	/* Init   Lower  Higher */
	{ 11, 0,  2, 8,  2, 0 },	/* Hit points */
	{  2, 0,  0, 2,  0, 2 },14,	/* Energy */
	10, 5, 0, 2, 10, A_INT, SPE_SLOW_MONSTER,   -9
},
{	{"Barbarian", 0}, {
	{"Plunderer",   "Plunderess"},
	{"Pillager",    0},
	{"Bandit",      0},
	{"Brigand",     0},
	{"Raider",      0},
	{"Reaver",      0},
	{"Slayer",      0},
	{"Chieftain",   "Chieftainess"},
	{"Conqueror",   "Conqueress"} },
	GOD_MITRA, GOD_CROM, GOD_SET, /* Hyborian */
	GOD_SET,
	"Bar", "the Camp of the Duali Tribe", "the Duali Oasis",
	PM_BARBARIAN, NON_PM, NON_PM,
	PM_PELIAS, PM_CHIEFTAIN, PM_THOTH_AMON,
	PM_OGRE, PM_TROLL, S_OGRE, S_TROLL,
	ART_HEART_OF_AHRIMAN,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ORC|SA_VAMPIRE|SA_HALF_DRAGON|SA_CENTAUR, ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  16,  7,  7, 15, 16,  6 },
	{  30,  6,  7, 20, 30,  7 },
	/* Init   Lower  Higher */
	{ 14, 0,  0,12,  0, 4 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },10,	/* Energy */
	10, 14, 0, 0,  8, A_INT, SPE_HASTE_SELF,      -1000
},
{	{"Binder", 		 0}, {
	{"Exile",        0},
	{"Heretic",      0},
	{"Cultist",      0},
	{"Binder",       0},
	{"Akousmatikoi", 0},
	{"Mathematikoi", 0},
	{"Doctor",       0},
	{"Unbinder",     0},
	{"Gnostikos",    0} },
	0, 0, 0,	/* chosen randomly from among the other roles */
	0,
	"Bin", "the lost library", "the Tower of Woe",
	PM_EXILE, NON_PM, NON_PM,
	PM_STRANGE_CORPSE, PM_PEASANT, PM_ACERERAK,
	PM_SKELETON, PM_LICH, S_HUMAN, S_HUMANOID,
	ART_PEN_OF_THE_VOID,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_DWARF|SA_GNOME|SA_ELF|SA_ORC|SA_CLOCKWORK|SA_VAMPIRE|SA_HALF_DRAGON|SA_CHIROPTERAN|SA_YUKI_ONNA|SA_FORMIAN|SA_DRIDER|SA_CENTAUR|SA_SILVERMAN, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_CHAOTIC|ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{  6,  6,  6,  6,  6,  6 },
	{ 11,  9,  9, 11, 11,  9 },
	/* Init   Lower  Higher */
	{ 11, 0,  0, 10,  0, 3 },	/* Hit points */
	{  5, 0,  0,  1,  1, 0 },15,	/* Energy */
	-5, 10, 5, 10,  25, 0/*Special*/, SPE_SLEEP, -14
},
{	{"Caveman", "Cavewoman"}, {
	{"Troglodyte",  0},
	{"Aborigine",   0},
	{"Wanderer",    0},
	{"Vagrant",     0},
	{"Wayfarer",    0},
	{"Roamer",      0},
	{"Nomad",       0},
	{"Rover",       0},
	{"Pioneer",     0} },
	GOD_ANU, GOD_ISHTAR, GOD_ANSHAR, /* Babylonian */
	GOD_NERGAL,
	"Cav", "the Caves of the Ancestors", "the Dragon's Lair",
	PM_CAVEMAN, PM_CAVEWOMAN, PM_LITTLE_DOG,
	PM_SHAMAN_KARNOV, PM_NEANDERTHAL, PM_CHROMATIC_DRAGON,
	PM_BUGBEAR, PM_HILL_GIANT, S_HUMANOID, S_GIANT,
	ART_SCEPTRE_OF_MIGHT,
	SA_HUMAN|SA_DWARF|SA_GNOME|SA_HALF_DRAGON|SA_CHIROPTERAN|SA_FORMIAN, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{  10,  7,  7,  7,  8,  6 },
	{  30,  6,  7, 20, 30,  7 },
	/* Init   Lower  Higher */
	{ 14, 0,  0,10,  0, 4 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },10,	/* Energy */
	0, 12, 0, 1,  8, A_INT, SPE_DIG, -1000
},
#ifdef CONVICT
{	{"Convict", 0}, {
	{"Detainee",     0},
	{"Inmate",   0},
	{"Jail-bird",0},
	{"Prisoner",0},
	{"Outlaw",    0},
	{"Crook",   0},
	{"Desperado",     0},
	{"Felon",    0},
	{"Fugitive",  0} },
	GOD_ILMATER, GOD_GRUMBAR, GOD_TYMORA,	/* Faerunian */
	GOD_UMBERLEE,
	"Con", "Castle Waterdeep Dungeon", "the Warden's Level",
	PM_CONVICT, NON_PM, PM_SEWER_RAT,
	PM_ROBERT_THE_LIFER, PM_INMATE, PM_WARDEN_ARIANNA,
	PM_SOLDIER_ANT, PM_MALKUTH_SEPHIRAH, S_RODENT, S_SPIDER,
	ART_IRON_SPOON_OF_LIBERATION,
	// ART_IRON_BALL_OF_LIBERATION,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_DWARF|SA_GNOME|SA_ORC|SA_ELF|SA_VAMPIRE|SA_HALF_DRAGON|SA_CHIROPTERAN|SA_YUKI_ONNA|SA_DRIDER, ROLE_MALE|ROLE_FEMALE |
	  ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  10,  7,  7,  7, 13,  6 },
	{  20, 20, 10, 20, 20, 10 },
	/* Init   Lower  Higher */
	{  8, 0,  0,10,  0, 0 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },10,	/* Energy */
	-10, 5, 0, 2, 10, A_INT, SPE_TELEPORT_AWAY,   -19
},
#endif	/* CONVICT */
{	{"Healer", 0}, {
	{"Rhizotomist",    0},
	{"Empiric",        0},
	{"Embalmer",       0},
	{"Dresser",        0},
	{"Medicus ossium", "Medica ossium"},
	{"Herbalist",      0},
	{"Magister",       "Magistra"},
	{"Physician",      0},
	{"Chirurgeon",     0} },
	GOD_ATHENA, GOD_HERMES, GOD_POSEIDON, /* Greek */
	GOD_ERIS,
	"Hea", "the Temple of Epidaurus", "the Temple of Coeus",
	PM_HEALER, NON_PM, NON_PM,
	PM_HIPPOCRATES, PM_ATTENDANT, PM_CYCLOPS,
	PM_GIANT_RAT, PM_SNAKE, S_RODENT, S_YETI,
	ART_STAFF_OF_AESCULAPIUS,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF|SA_GNOME|SA_YUKI_ONNA|SA_CENTAUR|SA_DRIDER, ROLE_MALE|ROLE_FEMALE | ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{   7, 13, 11,  7, 11, 16 },
	{   5, 30, 20, 15, 25, 5 },
	/* Init   Lower  Higher */
	{ 11, 0,  1, 8,  1, 2 },	/* Hit points */
	{  1, 4,  1, 2,  0, 3 },20,	/* Energy */
	10, 3,-3, 2, 10, A_INT, SPE_FULL_HEALING,   -14
},
{	{"Knight", 0}, {
	{"Gallant",     0},
	{"Esquire",     0},
	{"Bachelor",    0},
	{"Sergeant",    0},
	{"Knight",      0},
	{"Banneret",    0},
	{"Chevalier",   "Chevaliere"},
	{"Seignieur",   "Dame"},
	{"Paladin",     0} },
	GOD_LUGH, GOD_BRIGIT, GOD_MANANNAN_MAC_LIR, /* Celtic */
	GOD_BALAR,
	"Kni", "Camelot Castle", "the Isle of Glass",
	PM_KNIGHT, NON_PM, PM_PONY,
	PM_KING_ARTHUR, PM_PAGE, PM_NIMUNE,
	PM_QUASIT, PM_ELF_LORD, S_IMP, S_NYMPH, /*demons and fairies*/
	ART_MAGIC_MIRROR_OF_MERLIN,
	SA_DWARF|SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_CLOCKWORK|SA_HALF_DRAGON|SA_CENTAUR|SA_SILVERMAN, ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL,
	/* Str Int Wis Dex Con Cha */
	{  13,  7, 14,  8, 10, 17 },
	{  30, 15, 15, 10, 20, 10 },
	/* Init   Lower  Higher */
	{ 14, 0,  0,10,  1, 2 },	/* Hit points */
	{  1, 4,  1, 2,  0, 3 },10,	/* Energy */
	10, 8,-2, 0,  9, A_WIS, SPE_TURN_UNDEAD, -1000
},
{	{"Kensei", 0}, {
	{"Ikkyu",       0},
	{"Shodan",      0},
	{"Renshi",      0},
	{"Kyoshi",      0},
	{"Hachidan",    0}, 
	{"Hanshi",      0},
	{"Kengo",       0},
	{"Meijin",      0},
	{"Kensei",      0} },
	GOD_KANNON, GOD_FUDO_MYOO, GOD_SHUKONGOSHIN, /* Chinese */
	GOD_AKUMA,
	"Ken", "the mountain shrine",
	  "the haunted castle",
	PM_KENSEI, NON_PM, NON_PM,
	PM_HERMIT_MASTER, PM_DISCIPLE, PM_BLUE_EYED_FOX,
	PM_FOX, PM_ORC_CAPTAIN, S_OGRE, S_NYMPH,
	ART_EYE_OF_JIROSHIN,
	SA_GITH|SA_HUMAN|SA_ELF|SA_YUKI_ONNA|SA_AASIMAR, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  13,  7, 13, 10, 10, 13 },
	{  20, 10, 20, 20, 15, 15 },
	/* Init   Lower  Higher */
	{  8, 0,  0, 8,  0, 8 },	/* Hit points */
	{  8, 0,  1, 2,  0, 4 },10,	/* Energy */
	10, 8,-2, 2, 20, A_WIS, SPE_DETECT_UNSEEN, -24
},
{	{"Monk", 0}, {
	{"Candidate",         0},
	{"Novice",            0},
	{"Initiate",          0},
	{"Student of Stones", 0},
	{"Student of Waters", 0},
	{"Student of Metals", 0},
	{"Student of Winds",  0},
	{"Student of Fire",   0},
	{"Master",            0} },
	GOD_PRINCE_NEZHA, GOD_LAOZI, GOD_THE_HUNSHI_SIHOU, /* Chinese */
	GOD_HUNDUN,
	"Mon", "the Monastery of Chan-Sune",
	  "the Monastery of the Earth-Lord",
	PM_MONK, NON_PM, NON_PM,
	PM_GRAND_MASTER, PM_ABBOT, PM_MASTER_KAEN,
	NON_PM, NON_PM, NON_PM, NON_PM,
	ART_EYE_OF_THE_OVERWORLD,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_CLOCKWORK|SA_CHIROPTERAN|SA_HALF_DRAGON|SA_YUKI_ONNA, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  10,  7,  8,  8,  7,  7 },
	{  25, 10, 20, 20, 15, 10 },
	/* Init   Lower  Higher */
	{  8, 0,  0, 8,  0, 8 },	/* Hit points */
	{  8, 0,  0, 2,  0, 4 },10,	/* Energy */
	10, 8,-2, 2, 20, A_WIS, SPE_RESTORE_ABILITY, -24
},
{	{"Madman", "Madwoman"}, {
	{"Ward",     0},
	{"Escapee",   0},
	{"Drifter",0},
	{"Derelict",0},
	{"Raver",    0},
	{"Lunatic",   0},
	{"Maniac",     0},
	{"Augur",    0},
	{"Seer",  0} },
	GOD_ZO_KALAR, GOD_LOBON, GOD_TAMASH,	/* Dreamlands */
	GOD_GURATHNAKA,
	"Mad", "Archer Asylum", "the ground floor",
	PM_MADMAN, PM_MADWOMAN, NON_PM,
	PM_CASSILDA_THE_IRON_MAIDEN, PM_PATIENT, PM_DOCTOR_ARCHER,
	PM_ENORMOUS_RAT, PM_CONTAMINATED_PATIENT, S_RODENT, S_WORM,
	//Switches to PM_LARGE_CAT, PM_CONTAMINATED_PATIENT, S_WORM, S_BAT from locate level onwards
	ART_STAR_OF_HYPERNOTUS,
	SA_HUMAN|SA_DWARF|SA_GNOME|SA_ORC|SA_ELF|SA_VAMPIRE|SA_HALF_DRAGON|SA_YUKI_ONNA|SA_TIEFLING|SA_AASIMAR, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7, 10, 3, 10,  7, 10 },
	{  10, 10, 3, 20, 20, 30 },
	/* Init   Lower  Higher */
	{ 12, 0,  0, 8,  0, 1 },	/* Hit points */
	{  4, 3,  0, 1,  2, 4 },14,	/* Energy */
	0, 3,-2, 2, 10, A_CHA, SPE_CONFUSE_MONSTER, -24
},
	// "The Silver Fire", "_The Fury", "The Shadow",	/* Sorta-eberron */
	// "_The Inheritor", "_The Dawnflower", "_The Everbloom",	/* Sorta-glorion */
{	{"Nobleman", "Noblewoman"}, {
	{"Pargar",       0},
	{"Cneaz",	     0},
	{"Ban",		     0},
	{"Jude",	     0},
	{"Boier",	     0},
	{"Cupar",	     0},
	{"Clucer",	     0},
	{"Domn",	     0},
	{"Domnitor",     0} },
	GOD_GOD_THE_FATHER, GOD_MOTHER_EARTH, GOD_THE_SATAN, /* Romanian, sorta */
	GOD_THE_SATAN,
	"Nob", "your ancestral home",
	  "the rebel village",
	PM_NOBLEMAN, PM_NOBLEWOMAN, PM_PONY,
	PM_OLD_FORTUNE_TELLER, PM_SERVANT, PM_REBEL_RINGLEADER,
	PM_SOLDIER, PM_PEASANT, S_HUMANOID, S_HUMAN,
	ART_MANTLE_OF_HEAVEN,
	SA_DWARF|SA_ELF|SA_HUMAN|SA_VAMPIRE|SA_HALF_DRAGON, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   10,10,  7, 10,  7,  7 },
	{  20, 18, 10, 20, 15, 17 },
	/* Init   Lower  Higher */
	{ 10, 0,  0,10,  0, 2 },	/* Hit points */
	{  2, 2,  0, 2,  0, 2 },10,	/* Energy */
	10, 4,-4, 4, 8, A_INT, SPE_PROTECTION, -1000
},
{	{"Priest", "Priestess"}, {
	{"Aspirant",    0},
	{"Acolyte",     0},
	{"Adept",       0},
	{"Priest",      "Priestess"},
	{"Curate",      0},
	{"Canon",       "Canoness"},
	{"Lama",        0},
	{"Patriarch",   "Matriarch"},
	{"High Priest", "High Priestess"} },
	0, 0, 0,	/* chosen randomly from among the other roles */
	0,
	"Pri", "the Great Temple", "the Temple of the Legion",
	PM_PRIEST, PM_PRIESTESS, NON_PM,
	PM_ARCH_PRIEST, PM_ACOLYTE, PM_LEGION,
	PM_LEGIONNAIRE, PM_BLACK_PUDDING, S_ZOMBIE, S_PUDDING,
	ART_MITRE_OF_HOLINESS,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF|SA_CLOCKWORK|SA_HALF_DRAGON|SA_CHIROPTERAN, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7,  7, 10,  7,  7,  7 },
	{  15, 10, 30, 15, 20, 10 },
	/* Init   Lower  Higher */
	{ 12, 0,  1, 6,  0, 3 },	/* Hit points */
	{  4, 3,  2, 4,  0, 4 },10,	/* Energy */
	0, 3,-2, 1, 10, A_WIS, SPE_REMOVE_CURSE,    -7
},
{	{"Pirate", 0}, {
	{"Landlubber",    	0},
	{"Swabbie",        	0},
	{"Cutthroat",       0},
	{"Bosun",      		0},
	{"Second Mate",     0},
	{"First Mate",      0},
	{"Captain",			0},
	{"Pirate Lord",   	0},
	{"Dread Pirate",  	0} },
	GOD_THE_LORD, GOD_THE_DEEP_BLUE_SEA, GOD_THE_DEVIL,	/* Christian, sorta */
	GOD_THE_DEVIL,
	"Pir", "Tortuga", "Shipwreck Island",
	PM_PIRATE, NON_PM, NON_PM,
	PM_MAYOR_CUMMERBUND, PM_PIRATE_BROTHER, PM_BLACKBEARD_S_GHOST,
	PM_SKELETAL_PIRATE, PM_SOLDIER, S_RODENT, S_ELEMENTAL, /* Ghost pirates, soldiers, rats in the food stores, and the occasional storm*/
	ART_TREASURY_OF_PROTEUS,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF, ROLE_MALE|ROLE_FEMALE |
	  ROLE_CHAOTIC|ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{  10,  7, 7,  10, 10,  7 },
	{  22, 15, 10, 22, 20, 10 },
	/* Init   Lower  Higher */
	{ 30, 0,  0, 6,  0, 3 },	/* Hit points (10 +d10 for 11 levels comes up a bit over 30 +d6 for 11 levels) */
	{  1, 0,  0, 1,  0, 0 },12,	/* Energy */
	10, 8, 0, 2,  9, A_INT, SPE_CAUSE_FEAR,    -1000
},
  /* Note:  Rogue precedes Ranger so that use of `-R' on the command line
     retains its traditional meaning. */
{	{"Rogue", 0}, {
	{"Footpad",     0},
	{"Cutpurse",    0},
	{"Rogue",       0},
	{"Pilferer",    0},
	{"Robber",      0},
	{"Burglar",     0},
	{"Filcher",     0},
	{"Magsman",     "Magswoman"},
	{"Thief",       0} },
	GOD_ISSEK, GOD_MOG, GOD_KOS, /* Nehwon */
	GOD_EARTH_GOD,
	"Rog", "the Thieves' Guild Hall", "the Assassins' Guild Hall",
	PM_ROGUE, NON_PM, NON_PM,
	PM_MASTER_OF_THIEVES, PM_THUG, PM_MASTER_ASSASSIN,
	PM_LEPRECHAUN, PM_GUARDIAN_NAGA, S_NYMPH, S_NAGA,
	ART_MASTER_KEY_OF_THIEVERY,
	SA_HUMAN|SA_ORC|SA_VAMPIRE|SA_ELF|SA_HALF_DRAGON|SA_CHIROPTERAN|SA_SILVERMAN, ROLE_MALE|ROLE_FEMALE |
	  ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7,  7,  7, 10,  7,  6 },
	{  20, 10, 10, 30, 20, 10 },
	/* Init   Lower  Higher */
	{ 10, 0,  0, 8,  0, 2 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },11,	/* Energy */
	10, 8, 0, 1,  9, A_INT, SPE_DETECT_TREASURE, -1000
},
{	{"Ranger", 0}, {
	{"Tenderfoot",    0},
	{"Lookout",       0},
	{"Trailblazer",   0},
	{"Reconnoiterer", "Reconnoiteress"},
	{"Scout",         0},
	{"Arbalester",    0},	/* One skilled at crossbows */
	{"Archer",        0},
	{"Sharpshooter",  0},
	{"Marksman",      "Markswoman"} },
	GOD_APOLLO, GOD_LATONA, GOD_DIANA, /* Roman */
	GOD_PYTHON_DELPYNE,
	"Ran", "Orion's camp", "the cave of the wumpus",
	PM_RANGER, NON_PM, PM_LITTLE_DOG /* Orion & canis major */,
	PM_ORION, PM_HUNTER, PM_SCORPIUS,
	PM_FOREST_CENTAUR, PM_SCORPION, S_CENTAUR, S_SPIDER,
	ART_LONGBOW_OF_DIANA,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF|SA_GNOME|SA_ORC|SA_HALF_DRAGON|SA_CHIROPTERAN|SA_CENTAUR, ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{  13, 13, 13,  9, 13,  7 },
	{  30, 10, 10, 20, 20, 10 },
	/* Init   Lower  Higher */
	{ 13, 0,  0, 8,  0, 2 },	/* Hit points */
	{  1, 0,  1, 0,  1, 0 },12,	/* Energy */
	10, 9, 2, 1, 10, A_INT, SPE_INVISIBILITY,   -1000
},
{	{"Samurai", 0}, {
	{"Hatamoto",    0},  /* Banner Knight */
	{"Ronin",       0},  /* no allegiance */
	{"Ninja",       "Kunoichi"},  /* secret society */
	{"Joshu",       0},  /* heads a castle */
	{"Ryoshu",      0},  /* has a territory */
	{"Kokushu",     0},  /* heads a province */
	{"Daimyo",      0},  /* a samurai lord */
	{"Kuge",        0},  /* Noble of the Court */
	{"Shogun",      0} },/* supreme commander, warlord */
	GOD_AMATERASU_OMIKAMI, GOD_RAIJIN, GOD_SUSANOWO, /* Japanese */
	GOD_MAO,
	"Sam", "the Castle of the Taro Clan", "the Shogun's Castle",
	PM_SAMURAI, NON_PM, PM_LITTLE_DOG,
	PM_LORD_SATO, PM_ROSHI, PM_ASHIKAGA_TAKAUJI,
	PM_WOLF, PM_STALKER, S_DOG, S_ELEMENTAL,
	ART_TSURUGI_OF_MURAMASA,
	SA_HUMAN|SA_TIEFLING|SA_CLOCKWORK|SA_HALF_DRAGON|SA_YUKI_ONNA|SA_DRIDER, ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL,
	/* Str Int Wis Dex Con Cha */
	{  10,  8,  7, 10, 17,  6 },
	{  30, 10,  8, 30, 14,  8 },
	/* Init   Lower  Higher */
	{ 13, 0,  1, 8,  0, 2 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },11,	/* Energy */
	10, 10, 0, 0,  8, A_INT, SPE_CLAIRVOYANCE,    -10
},
#ifdef TOURIST
{	{"Tourist", 0}, {
	{"Rambler",     0},
	{"Sightseer",   0},
	{"Excursionist",0},
	{"Peregrinator","Peregrinatrix"},
	{"Traveler",    0},
	{"Journeyer",   0},
	{"Voyager",     0},
	{"Explorer",    0},
	{"Adventurer",  0} },
	GOD_BLIND_IO, GOD_THE_LADY, GOD_OFFLER, /* Discworld */
	GOD_BEL_SHAMHAROTH,
	"Tou", "Ankh-Morpork", "the Thieves' Guild Hall",
	PM_TOURIST, NON_PM, NON_PM,
	PM_TWOFLOWER, PM_GUIDE, PM_MASTER_OF_THIEVES,
	PM_DWARF, PM_ROCK_TROLL, S_RODENT, S_HUMANOID,
	ART_YENDORIAN_EXPRESS_CARD,
	SA_HUMAN, ROLE_MALE|ROLE_FEMALE | ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{   7, 10,  6,  7,  7, 10 },
	{  15, 10, 10, 15, 30, 20 },
	/* Init   Lower  Higher */
	{  8, 0,  0, 8,  0, 2 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },14,	/* Energy */
	0, 5, 1, 2, 10, A_INT, SPE_CHARM_MONSTER,   -15
},
#endif
#ifdef BARD
{	{"Troubadour", 0}, {
	{"Rhymer",      0},
	{"Lyrist",      0},
	{"Sonneteer",   0},
	{"Jongleur",    0},
	{"Troubadour",  0},
	{"Minstrel",    0},
	{"Lorist",      0},
	{"Bard",        0},
	{"Master Bard", 0} },
	GOD_APOLLON, GOD_PAN, GOD_DIONYSUS, /* Thracian? */
	GOD_HADES,
	"Brd", "the Conservatorium", "the Island of Anthemoessa",
	PM_BARD, NON_PM, NON_PM,
	PM_PINDAR, PM_RHYMER, PM_AGLAOPE,
	PM_SNAKE, PM_WHITE_UNICORN, S_SNAKE, S_UNICORN,
	ART_LYRE_OF_ORPHEUS,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF|SA_GNOME|SA_ORC|SA_CLOCKWORK|SA_HALF_DRAGON|SA_YUKI_ONNA|SA_VAMPIRE|SA_CENTAUR, ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7,  7,  7, 10,  6, 10 },
	{  10, 10, 15, 25, 10, 30 },
	/* Init   Lower  Higher */
	{ 11, 0,  0, 4,  1, 0 },	/* Hit points */
	{  4, 3,  1, 2,  0, 3 },10,	/* Energy */
	10, 3,-3, 2, 9, A_INT, SPE_CREATE_MONSTER, -24
},
#endif
{	{"Undead Hunter", 0}, {
	{"Assistant",   0},
	{"Berner",      0},
	{"Beater",      0},
	{"Inhumer",     0},
	{"Hunter",      0},
	{"Eliminator",  0},
	{"Exterminator",0},
	{"Vindicator",  0},
	{"Old Hunter",  0} },
	GOD_THE_COLLEGE, GOD_THE_CHOIR, GOD_DEFILEMENT, /* Bloodborne-ish */
	GOD_DEFILEMENT,
	"Hnt", "the Cathedral of Light", "the Haunted Forest",
	PM_UNDEAD_HUNTER, NON_PM, NON_PM,
	PM_VICAR_AMALIA, PM_VERGER, PM_INDEX_WOLF,
	PM_HUMAN_WEREWOLF, PM_MIST_WOLF, S_DOG, S_VORTEX,
	ART_STAKE_OF_WITHERING,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_VAMPIRE|SA_ORC|SA_YUKI_ONNA, ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7, 10, 10,  7,  7,  7 },
	{  18, 10, 10, 24, 18, 10 },
	/* Init   Lower  Higher */
	{ 14, 0,  0,10,  0, 2 },	/* Hit points */
	{  1, 3,  1, 2,  0, 6 },14,	/* Energy */
	0, 10, -10, 10, 10, A_INT, SPE_FIREBALL,   -19
},
{	{"Valkyrie", 0}, {
	{"Stripling",   0},
	{"Skirmisher",  0},
	{"Fighter",     0},
	{"Man-at-arms", "Woman-at-arms"},
	{"Warrior",     0},
	{"Swashbuckler",0},
	{"Hero",        "Heroine"},
	{"Champion",    0},
	{"Lord",        "Lady"} },
	GOD_TYR, GOD_ODIN, GOD_LOKI, /* Norse */
	GOD_HEL,
	"Val", "the Shrine of Destiny", "the cave of Surtur",
	PM_VALKYRIE, NON_PM, NON_PM /*PM_WINTER_WOLF_CUB*/,
	PM_NORN, PM_WARRIOR, PM_LORD_SURTUR,
	PM_FIRE_ANT, PM_FIRE_GIANT, S_ANT, S_GIANT,
	ART_ORB_OF_FATE,
	SA_HUMAN|SA_DWARF|SA_AASIMAR|SA_YUKI_ONNA|SA_FORMIAN, ROLE_FEMALE | ROLE_LAWFUL|ROLE_NEUTRAL,
	/* Str Int Wis Dex Con Cha */
	{  12,  10, 12, 10, 10, 12 },
	{  18,  14, 16, 18, 20, 14 },
	/* Init   Lower  Higher */
	{ 14, 0,  1,10,  1, 2 },	/* Hit points */
	{  1, 0,  2, 2,  0, 2 },10,	/* Energy */
	0, 10,-2, 0,  9, A_WIS, SPE_CONE_OF_COLD,    -1000 /*Valks CAN ALWAYS cast Cone of Cold*/
},
{	{"Wizard", 0}, {
	{"Evoker",      0},
	{"Conjurer",    0},
	{"Thaumaturge", 0},
	{"Magician",    0},
	{"Enchanter",   "Enchantress"},
	{"Sorcerer",    "Sorceress"},
	{"Necromancer", 0},
	{"Wizard",      0},
	{"Archmage",        0} },
	GOD_PTAH, GOD_THOTH, GOD_ANHUR, /* Egyptian */
	GOD_APEP,
	"Wiz", "the Lonely Tower", "the Tower of Darkness",
	PM_WIZARD, NON_PM, PM_KITTEN,
	PM_NEFERET_THE_GREEN, PM_APPRENTICE, PM_DARK_ONE,
	PM_VAMPIRE_BAT, PM_XORN, S_BAT, S_WRAITH,
	ART_EYE_OF_THE_AETHIOPICA,
	SA_HUMAN|SA_TIEFLING|SA_AASIMAR|SA_ELF|SA_GNOME|SA_ORC|SA_VAMPIRE|SA_HALF_DRAGON, ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	/* Str Int Wis Dex Con Cha */
	{   7, 10,  7,  7,  7,  7 },
	{  10, 30, 10, 20, 20, 10 },
	/* Init   Lower  Higher */
	{ 10, 0,  0, 4,  0, 1 },	/* Hit points */
	{  4, 3,  2, 4,  0, 6 },12,	/* Energy */
	0, 1, 0, 3, 10, A_INT, SPE_MAGIC_MISSILE,   -5
},
/* Array terminator */
{{0, 0}}
};

const struct Role WtWrole = {
	{"Worm that Walks", 0}, {
	{"",      0},
	{"",0},
	{"",0},
	{"",     0},
	{"",   0},
	{"",   0},
	{"",0},
	{"",   0},
	{"",     0} },
	0, 0, 0, /* Determined by Mask */
	0,
	"", "", "", /* Determined by Mask */
	PM_WORM_THAT_WALKS, NON_PM, NON_PM,
	NON_PM, NON_PM, NON_PM, /* Determined by Mask */
	NON_PM, NON_PM, NON_PM, NON_PM, /* Determined by Mask */
	0, /* Determined by Mask */
	0, /* Determined by Mask */
	0, /* Determined by Mask */
	/* Str Int Wis Dex Con Cha */
	{  3,  3,  3,  3,  3,  3 },
	{ 10, 10, 10, 10, 10, 10 },
	/* Init   Lower  Higher */
	{ 11, 0,  0, 8,  1, 0 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },14,	/* Energy */
	10, 5, 0, 2, 10, A_INT, SPE_MAGIC_MAPPING,   -9
};

/*
{	{"Ranger", 0}, {
	{"Tenderfoot",    0},
	{"Lookout",       0},
	{"Trailblazer",   0},
	{"Reconnoiterer", "Reconnoiteress"},
	{"Scout",         0},
	{"Arbalester",    0},
	{"Archer",        0},
	{"Sharpshooter",  0},
	{"Marksman",      "Markswoman"} },
	0, 0, 0,
	"Ran", "Orion's camp", "the cave of the wumpus",
	PM_RANGER, NON_PM, PM_LITTLE_DOG,
	PM_ORION, PM_HUNTER, PM_SCORPIUS,						//Should be PM_NECROMACER, PM_HIGH_ELF, 
	PM_FOREST_CENTAUR, PM_SCORPION, S_CENTAUR, S_SPIDER,	//Should be PM_MORDOR_ORC, PM_OLOG_HAI, S_ORC, S_TROLL
	ART_LONGBOW_OF_DIANA,
	SA_HUMAN|SA_ELF|SA_GNOME|SA_ORC | ROLE_MALE|ROLE_FEMALE |
	  ROLE_NEUTRAL|ROLE_CHAOTIC,
	// Str Int Wis Dex Con Cha
	{  13, 13, 13,  9, 13,  7 },
	{  30, 10, 10, 20, 20, 10 },
	// Init   Lower  Higher
	{ 13, 0,  0, 6,  1, 0 },	// Hit points
	{  1, 0,  0, 1,  0, 1 },12,	// Energy (Ranger)
	{  4, 3,  0, 2,  0, 3 },12,	// Energy (Wizard)
	10, 9, 2, 1, 10, A_INT, SPE_INVISIBILITY,   -13
} 
*/
struct RoleName DwarfRanks[9] = {
	{"Khuzd",       	0},
	{"Khuzd",       	0},  /* dwarf */
	{"Felakgundu",		0},	 /* cave digger (Q.) ['a] */
	{"Azaghal",     	0},  /* warrior? */
	{"Khuzdu-barak",	0},	 /* Dwarf of Axes - guess */
	{"Khuzdu-ganad",	0},  /* Dwarf of Halls - guess */
	{"Khuzdu-kibil",	0},  /* Dwarf of silver - guess */
	{"Khuzdu-gathal",	0},  /* Dwarf of fortresses - guess */
	{"Zubd",     		0}}; /* Lord (as in lord of moria) - guess */
	

int ElfRangerFavoredSpell = SPE_DETECT_MONSTERS;
int ElfRangerFavoredBonus = -26;

struct RoleName ElfRangerRanks[9] = {
	{"Edhel",       "Elleth"},
	{"Edhel",       "Elleth"},      /* elf-maid */
	{"Ohtar",       "Ohtie"},       /* warrior */
	{"Kano",			/* commander (Q.) ['a] */
			"Kanie"},	/* educated guess, until further research- SAC */
	{"Arandur",			/* king's servant, minister (Q.) - guess */
			"Aranduriel"},	/* educated guess */
	{"Hir",         "Hiril"},       /* lord, lady (S.) ['ir] */
	{"Aredhel",     "Arwen"},       /* noble elf, maiden (S.) */
	{"Ernil",       "Elentariel"},  /* prince (S.), elf-maiden (Q.) */
	{"Elentar",     "Elentari"}};	/* Star-king, -queen (Q.) */

int DrowPriestessFavoredSpell = SPE_CREATE_FAMILIAR;
int DrowPriestessFavoredBonus = -20;

struct RoleName DrowRanks[9] = {
	{"Wiu",			"Ligrr"},		/* boy, girl */
	{"Wanre",		"Wenress"},		/* servant, maiden */
	{"Glenn",		"Kyorl"},		/* soldier, guard*/
	{"Elg'hasek",	"Venta'kyorl"},	/* ranger, captain */
	{"Beldrar",		"An'kin"},		/* builder, teacher */
	{"Helothann",		"Jallil"},	/* traveler, lady */
	{"Linthar",     "Sil'in"},		/* bard, noble */
	{"Kas'ka",       "Qu'ess"},		/* merchant, prince */
	{"Zil",     "Val'sharess"}};	/* Consort, Queen */
	

struct RoleName FemHDNobRanks[9] = {
	{"Deprived",   		0},
	{"Forlorn Wanderer",0},
	{"Forest Hunter",	0},
	{"Forlorn Warrior", 0},
	{"Knight Errant",	0},
	{"Winter Herald",	0},
	{"Livid Saint",		0},
	{"Heir of Frost",	0},
	{"Lord of Rime",	0}};

/* The player's role, created at runtime from initial
 * choices.  This may be munged in role_init().
 */

struct Role urole =
{	{"Undefined", 0}, { {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0} },
	GOD_NONE, GOD_NONE, GOD_NONE, GOD_NONE, "Xxx", "home", "locate",
	NON_PM, NON_PM, NON_PM, NON_PM, NON_PM, NON_PM,
	NON_PM, NON_PM, 0, 0, 0, 0, 0,
	/* Str Int Wis Dex Con Cha */
	{   7,  7,  7,  7,  7,  7 },
	{  20, 15, 15, 20, 20, 10 },
	/* Init   Lower  Higher */
	{ 10, 0,  0, 8,  1, 0 },	/* Hit points */
	{  2, 0,  0, 2,  0, 3 },14,	/* Energy */
	0, 10, 0, 0,  4, A_INT, 0, -3
};



/* Table of all races */
const struct Race races[] = {
{	"human", "human", "humanity", "Hum", 'h',
	{"man", "woman"},
	PM_HUMAN, NON_PM, PM_HUMAN_MUMMY, PM_HUMAN,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_HUMAN,
	MA_HUMAN, 0, MA_GNOME|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_ABJURATION, -20
},
{	"clockwork automaton", "automatic", "clockwork-kind", "Clk", 'c',
	{0, 0},
	PM_CLOCKWORK_AUTOMATON, NON_PM, NON_PM, NON_PM,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_NEUTRAL,
	SA_CLOCKWORK,
	MA_CLOCK, MA_DWARF, MA_GNOME,
	/*    Str     Int Wis Dex Con Cha */
	{      8,      8,  8,  8,  8,  8 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  3, 0,  3, 0,  3, 0 },	/* Hit points */
	{  3, 0,  3, 0,  3, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_WIZARD_LOCK, -1000
},
{	"chiropteran", "chiropteric", "chiropteran-hood", "Bat", 'C',
	{0, 0},
	PM_CHIROPTERAN, NON_PM, PM_CHIROPTERAN_MUMMY, PM_CHIROPTERAN,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_CHAOTIC|ROLE_NEUTRAL,
	SA_CHIROPTERAN,
	MA_ANIMAL, 0, MA_GNOME|MA_DWARF,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR19(20),  16, 16, 20, 14, 16 },
	/* Init   Lower  Higher */
	{  5, 0,  1, 6,  1, 2 },	/* Hit points */
	{  0, 0,  0, 0,  0, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_MAGIC_MAPPING, -15
},
{	"dwarf", "dwarven", "dwarvenkind", "Dwa", 'd',
	{0, 0},
	PM_DWARF, NON_PM, PM_DWARF_MUMMY, PM_DWARF,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL,
	SA_DWARF,
	MA_DWARF, MA_DWARF|MA_GNOME, MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 16, 16, 20, 20, 16 },
	/* Init   Lower  Higher */
	{  4, 0,  1, 3,  2, 0 },	/* Hit points */
	{  0, 0,  0, 0,  0, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_DIG, -15
},
{	"drow", "droven", "drovenkind", "Dro", 'D',
	{"hedrow", "drow"},
	PM_DROW, NON_PM, PM_DROW_MUMMY, PM_HEDROW_ZOMBIE,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_ELF,
	MA_ELF, 0, MA_FEY|MA_ELF|MA_ORC,
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{   18,    20, 18, 20, 16, 20 },
	/* Init   Lower  Higher */
	{  8, 0,  0, 8,  1, 0 },	/* Hit points */
	{  8, 0,  0, 8,  0, 4 },	/* Energy */
	NO_NIGHTVISION,
	SPE_SLEEP, -5
},
{	"elf", "elven", "elvenkind", "Elf", 'e',
	{"elf", "elf-maid"},
	PM_ELF, NON_PM, PM_ELF_MUMMY, PM_ELF,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_ELF,
	MA_ELF, MA_ELF, MA_ORC,
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{   18,    20, 20, 20, 16, 18 },
	/* Init   Lower  Higher */
	{   7, 0,  3, 0,  0, 3 },	/* Hit points */
	{   7, 0,  3, 0,  3, 0 },	/* Energy */
	NIGHTVISION3,
	SPE_REMOVE_CURSE, -10
},
{	"formian", "formian", "formianhood", "For", 'f',
	{0, 0},
	PM_FORMIAN, NON_PM, PM_FORMIAN_MUMMY, PM_FORMIAN,
	ROLE_FEMALE | ROLE_LAWFUL,
	SA_FORMIAN,
	MA_INSECTOID, MA_INSECTOID, MA_DWARF|MA_GNOME|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{STR18(100),  16, 18, 18, 18, 15 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  0, 2,  0, 1 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_DIG, -10
},
{	"gnome", "gnomish", "gnomehood", "Gno", 'g',
	{0, 0},
	PM_GNOME, NON_PM, PM_GNOME_MUMMY, PM_GNOME,
	ROLE_MALE|ROLE_FEMALE | ROLE_NEUTRAL,
	SA_GNOME,
	MA_GNOME, MA_DWARF|MA_GNOME, MA_HUMAN,
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{STR18(50),19, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  1, 0,  0, 0,  0, 6 },	/* Hit points */
	{ 12, 0,  4, 0,  2, 2 },	/* Energy */
	NIGHTVISION2,
	SPE_INVISIBILITY, -10
},
{	"half-dragon", "half-dragon", "half-dragonhood", "Hlf", 'H',
	{0, 0},
	PM_HALF_DRAGON, NON_PM, PM_HALF_DRAGON_MUMMY, PM_HALF_DRAGON,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_CHAOTIC|ROLE_NEUTRAL,
	SA_HALF_DRAGON,
	MA_DRAGON, 0, MA_ELF|MA_DWARF,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR19(25),  20, 20, 10, 20, 20 },
	/* Init   Lower  Higher */
	{  4, 0,  1, 4,  2, 0 },	/* Hit points */
	{  4, 0,  0, 4,  2, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_DETECT_TREASURE, -10
},
{	"incantifier", "incantifier", "wanterkind", "Inc", 'i',
	{0, 0},
	PM_INCANTIFIER, NON_PM, PM_HUMAN_MUMMY, PM_HUMAN,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_HUMAN,
	MA_HUMAN, 0, MA_GNOME|MA_ORC|MA_ELF,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  1, 2,  0, 1 },	/* Hit points */
	{  0, 0,  100, 0, 100, 0 },		/* Energy */
	NORMALNIGHTVIS
	//Note: Bonus to all spells.
},
{	"orc", "orcish", "orcdom", "Orc", 'o',
	{0, 0},
	PM_ORC, NON_PM, PM_ORC_MUMMY, PM_ORC,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_ORC,
	MA_ORC, 0, MA_FEY|MA_HUMAN|MA_ELF|MA_DWARF,
	/*  Str    Int Wis Dex Con Cha */
	{   3,      3,  3,  3,  3,  3 },
	{   18 ,   16, 16, 18, 18, 16 },
	/* Init   Lower  Higher */
	{  1, 0,  0, 1,  0, 8 },	/* Hit points */
	{  1, 0,  1, 0,  1, 0 },	/* Energy */
	NIGHTVISION2,
	SPE_CANCELLATION, -15
},
{	"drider", "dridic", "driderhood", "Dri", 'r',
	{0, 0},
	PM_DRIDER, NON_PM, PM_DRIDER_MUMMY, PM_DRIDER,
	ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_DRIDER,
	MA_ELF, 0, MA_FEY|MA_ELF|MA_ORC|MA_DROW,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 20, 18, 20, 16, 20 },
	/* Init   Lower  Higher */
	{  4, 0,  0, 4,  0, 1 },	/* Hit points */
	{  4, 0,  0, 4,  0, 2 },	/* Energy */
	NO_NIGHTVISION,
	SPE_SLEEP, -5
},
{	"centaur", "centaur", "centaurhood", "Cen", 'u',
	{0, 0},
	PM_CENTAUR, NON_PM, PM_CENTAUR_MUMMY, PM_CENTAUR,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_CENTAUR,
	MA_DEMIHUMAN, MA_ANIMAL, MA_HUMAN|MA_ELF|MA_DWARF|MA_GNOME|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_HASTE_SELF, -20
},
{	"tiefling", "tiefling", "tieflinghood", "Tie", 'T',
	{0, 0},
	PM_TIEFLING, NON_PM, PM_TIEFLING_MUMMY, PM_TIEFLING,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_TIEFLING,
	MA_HUMAN, 0, MA_GNOME|MA_ORC|MA_DWARF,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ 	  16,     20, 16, 18, 18, 20 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_ABJURATION, -20
},
{	"vampire", "vampiric", "vampirehood", "Vam", 'v',
	{"vampire", "vampiress"},
	PM_VAMPIRE, NON_PM, PM_HUMAN_MUMMY, PM_HUMAN,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC|ROLE_NEUTRAL,
	SA_VAMPIRE,
	MA_VAMPIRE, 0, MA_FEY|MA_ELF|MA_GNOME|MA_DWARF|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR19(19), 18, 18, 20, 20, 20 },
	/* Init   Lower  Higher */
	{  3, 0,  0, 4,  2, 0 },	/* Hit points */
	{  3, 0,  4, 0,  4, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_DRAIN_LIFE, -5
},
{	"yuki-onna", "yuki-onnic", "feyhood", "Swn", 'y',
	{0, 0},
	PM_YUKI_ONNA, NON_PM, PM_HUMAN_MUMMY, PM_YUKI_ONNA,
	ROLE_FEMALE | ROLE_LAWFUL|ROLE_CHAOTIC|ROLE_NEUTRAL,
	SA_YUKI_ONNA,
	MA_FEY, 0, MA_ELF,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{     16,     18, 18, 20, 14, 20 },
	/* Init   Lower  Higher */
	{  2, 0,  1, 2,  0, 1 },	/* Hit points */
	{  2, 0,  3, 0,  3, 0 },	/* Energy */
	NORMALNIGHTVIS,
	SPE_CHARM_MONSTER, -15
},
{	"gith", "gith", "githhood", "Gth", 'G',
	{0, 0},
	PM_GITH, NON_PM, PM_HUMAN_MUMMY, PM_GITH,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_CHAOTIC,
	SA_GITH,
	MA_REPTILIAN, 0, 0,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(50),  20, 20, 18, 18, 20 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_FORCE_BOLT, -1000
},
{	"silverfish", "silverish", "silverhood", "Sil", 'a',
	{"silverman", "silverwoman"},
	PM_SILVERMAN, NON_PM, PM_SILVERMAN, PM_SILVERMAN,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_SILVERMAN,
	0, 0, ~0, /* Everyone */
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  12,0,  2, 4,  0, 2 },	/* Hit points */
	{  1, 0,  0, 1,  0, 1 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_TURN_UNDEAD, -20
},
{	"aasimar", "aasimaran", "aasimarhood", "Aas", 'A',
	{0, 0},
	PM_AASIMAR, NON_PM, PM_AASIMAR_MUMMY, PM_AASIMAR,
	ROLE_MALE|ROLE_FEMALE |
	  ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_AASIMAR,
	MA_MINION, MA_GNOME|MA_DWARF|MA_ELF|MA_HUMAN, MA_DROW|MA_ELEMENTAL|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR19(20),  18, 20, 18, 14, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_ABJURATION, -20
},
/* Array terminator */
{ 0 }};


/* The player's race, created at runtime from initial
 * choices.  This may be munged in role_init().
 */
struct Race urace =
{	"something", "undefined", "something", "Xxx", 0,
	{0, 0},
	NON_PM, NON_PM, NON_PM, NON_PM,
	0, 0, 0, 0, 0,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 2,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },	/* Energy */
	NO_NIGHTVISION
};

struct Race myrkalfr = 
{	"myrkalfr", "myrkalfar", "myrkalfrkind", "Dro", 0,
	{"myrkalfr", "myrkalfr"},
	PM_MYRKALFR, NON_PM, PM_DROW_MUMMY, PM_HEDROW_ZOMBIE,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_ELF,
	MA_ELF, 0, MA_ELF|MA_ORC|MA_DROW,
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{   18,    20, 20, 18, 16, 18 },
	/* Init   Lower  Higher */
	{  7, 1,  1, 2,  1, 0 },	/* Hit points */
	{  7, 1,  1, 2,  3, 0 },	/* Energy */
	NO_NIGHTVISION
};

struct Race android = 
{	"android", "android", "android-kind", "And", 0,
	{"android", "gynoid"},
	PM_ANDROID, PM_GYNOID, PM_MUMMIFIED_ANDROID, PM_FLAYED_ANDROID,
	ROLE_MALE|ROLE_FEMALE | ROLE_NEUTRAL,
	SA_CLOCKWORK,
	MA_CLOCK, 0, MA_ORC,
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{   STR19(20),    18, 16, 22, 22, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  1, 3,  1, 0 },	/* Hit points */
	{  1, 0,  1, 0,  1, 0 },	/* Energy */
	NO_NIGHTVISION
};

struct Race githyanki =
{	"Githyanki", "githyanki", "githhood", "Ynk", 0,
	{0, 0},
	PM_GITHYANKI, NON_PM, PM_HUMAN_MUMMY, PM_GITHYANKI,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL,
	SA_GITH,
	MA_REPTILIAN, MA_DRAGON, MA_FEY|MA_ELF|MA_GNOME|MA_DWARF|MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(50),  20, 16, 18, 18, 20 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_FORCE_BOLT, -1000
};

struct Race githzerai =
{	"Githzerai", "githzerai", "githhood", "Zer", 0,
	{0, 0},
	PM_GITHZERAI, NON_PM, PM_HUMAN_MUMMY, PM_GITHZERAI,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_GITH,
	MA_REPTILIAN, MA_ELEMENTAL, MA_ORC,
	/*    Str     Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ STR18(50),  16, 20, 18, 18, 20 },
	/* Init   Lower  Higher */
	{  2, 0,  0, 4,  1, 0 },	/* Hit points */
	{  1, 0,  2, 0,  2, 0 },		/* Energy */
	NORMALNIGHTVIS,
	SPE_PROTECTION, -1000
};

struct Race silverknight = 
{	"silverknight", "silverknight", "silverknight-kind", "Skn", 0,
	{0, 0},
	PM_SILVERKNIGHT, NON_PM, PM_SILVERKNIGHT, PM_SILVERKNIGHT,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_SILVERMAN,
	0, 0, ~0, /* Everyone */
	/*  Str    Int Wis Dex Con Cha */
	{    3,     3,  3,  3,  3,  3 },
	{ STR18(100), 18, 18, 18, 18, 18 },
	/* Init   Lower  Higher */
	{  2, 0,  1, 3,  1, 0 },	/* Hit points */
	{  1, 0,  1, 0,  1, 0 },	/* Energy */
	NO_NIGHTVISION
};

struct Race drow_tiefling =
{	"dark fey'ri", "dark fey'ri", "dark fey'rihood", "Dfk", 0,
	{0, 0},
	PM_DARK_FEY_RI, NON_PM, PM_DARK_FEY_RI_MUMMY, PM_DARK_FEY_RI,
	ROLE_MALE|ROLE_FEMALE | ROLE_CHAOTIC,
	SA_ELF,
	MA_ELF, 0, MA_FEY|MA_ELF|MA_ORC,
	/*  Str      Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ 	  15,     20, 16, 20, 16, 20 },
	/* Init   Lower  Higher */
	{  6, 0,  0, 6,  1, 0 },	/* Hit points */
	{  6, 0,  0, 6,  0, 4 },		/* Energy */
	NO_NIGHTVISION,
	SPE_SLEEP, -5
};

struct Race aasimar_drow =
{	"dokkimar", "dokkimar", "dokkimarhood", "Dok", 0,
	{0, 0},
	PM_DOKKIMAR, NON_PM, PM_DOKKIMAR_MUMMY, PM_DOKKIMAR,
	ROLE_MALE|ROLE_FEMALE | ROLE_LAWFUL|ROLE_NEUTRAL|ROLE_CHAOTIC,
	SA_AASIMAR,
	MA_ELF|MA_MINION, 0, MA_DEMON|MA_ORC,
	/*  Str      Int Wis Dex Con Cha */
	{      3,      3,  3,  3,  3,  3 },
	{ 	 STR18(100), 20, 20, 20, 12, 20 },
	/* Init   Lower  Higher */
	{  6, 0,  0, 6,  1, 0 },	/* Hit points */
	{  6, 0,  0, 6,  0, 4 },		/* Energy */
	NO_NIGHTVISION,
	SPE_ABJURATION, -20
};

/* Table of all genders */
const struct Gender genders[] = {
	{"male",	"he",	"him",	"his",	"Mal",	ROLE_MALE},
	{"female",	"she",	"her",	"her",	"Fem",	ROLE_FEMALE},
	{"neuter",	"it",	"it",	"its",	"Ntr",	ROLE_NEUTER}
};


/* Table of all alignments */
const struct Align aligns[] = {
	{"law",		"lawful",	"Law",	ROLE_LAWFUL,	A_LAWFUL},
	{"balance",	"neutral",	"Neu",	ROLE_NEUTRAL,	A_NEUTRAL},
	{"chaos",	"chaotic",	"Cha",	ROLE_CHAOTIC,	A_CHAOTIC},
	{"evil",	"unaligned",	"Una",	0,		A_NONE},
	{"void",	"non-aligned",	"Non",	0,		A_VOID}
};

STATIC_DCL char * FDECL(promptsep, (char *, int));
STATIC_DCL int FDECL(role_gendercount, (int));
STATIC_DCL int FDECL(race_alignmentcount, (int));

/* used by str2XXX() */
static char NEARDATA randomstr[] = "random";


boolean
validrole(rolenum)
	int rolenum;
{
	return (rolenum >= 0 && rolenum < SIZE(roles)-1);
}


int
randrole(ralign)
	int ralign;
{
	if(!ralign) return (rn2(SIZE(roles)-1));
	else{
		int rolenum=0,i,allowed = 0;
		for(i=0;i<SIZE(roles)-1;i++) if(roles[i].allow & ralign) allowed++;
		allowed = rnd(allowed);
		for(i=0;i<SIZE(roles)-1;i++) if(roles[i].allow & ralign) if(!(--allowed)) return i;
	}
	return 0;/* Backup, should never reach */
}

int
str2role(str)
	char *str;
{
	int i, len;

	/* Is str valid? */
	if (!str || !str[0])
	    return ROLE_NONE;

	/* Match as much of str as is provided */
	len = strlen(str);
	for (i = 0; roles[i].name.m; i++) {
	    /* Does it match the male name? */
	    if (!strncmpi(str, roles[i].name.m, len))
		return i;
	    /* Or the female name? */
	    if (roles[i].name.f && !strncmpi(str, roles[i].name.f, len))
		return i;
	    /* Or the filecode? */
	    if (!strcmpi(str, roles[i].filecode))
		return i;
	}

	if ((len == 1 && (*str == '*' || *str == '@')) ||
		!strncmpi(str, randomstr, len))
	    return ROLE_RANDOM;

	/* Couldn't find anything appropriate */
	return ROLE_NONE;
}

struct Role *
pm2role(tpm)
	int tpm;
{
	int i;
	for(i = 0; SIZE(roles)-1; i++){
		if(roles[i].malenum==tpm || roles[i].femalenum==tpm) return &roles[i];
	}
	return pm2role(PM_BARBARIAN); //default to barbarian
}


/* number of entries in aligns[], including the never-selectable ones */
#define NUM_ALIGNS	SIZE(aligns)
#define ALIGN_BIT(i)	(1 << (i))

/* Alignments (bit i for aligns[i]) open to a starting character of the given
 * role, race, and gender, which must all be valid. */
STATIC_OVL int
character_align_mask(int rolenum, int racenum, int gendnum)
{
	int role = roles[rolenum].malenum, race = races[racenum].malenum;
	int i, mask = 0;

	if (role == PM_EXILE)
		return ALIGN_BIT(INITALIGN_VOID);
#ifdef CONVICT
	if (role == PM_CONVICT)
		return ALIGN_BIT(INITALIGN_CHAOTIC);
#endif
	if (role == PM_ANACHRONONAUT && race == PM_DWARF)
		return ALIGN_BIT(INITALIGN_CHAOTIC);
#ifdef BARD
	if (role == PM_BARD && race == PM_CLOCKWORK_AUTOMATON)
		return ALIGN_BIT(INITALIGN_LAWFUL);
#endif
	if (role == PM_HEALER && race == PM_ELF)
		return ALIGN_BIT(INITALIGN_NEUTRAL);
	if ((race == PM_DROW || race == PM_DRIDER)
	    && role != PM_SAMURAI && role != PM_ANACHRONONAUT
	) {
		/* Kensei: neutral for now; needs a viperwhip kit */
		if (role == PM_KENSEI || role == PM_HEALER || gendnum == 0)
			return ALIGN_BIT(INITALIGN_NEUTRAL);
	}

	for (i = 0; i < ROLE_ALIGNS; i++)
		if (roles[rolenum].allow & races[racenum].allow & aligns[i].allow & ROLE_ALIGNMASK)
			mask |= ALIGN_BIT(i);
	return mask;
}

/* Can a legal starting character have this role, race, gender, and alignment?
 * Any of the four may be out of range (e.g. ROLE_NONE) to leave it open. */
STATIC_OVL boolean
character_possible(int rolenum, int racenum, int gendnum, int alignnum)
{
	int nroles = SIZE(roles) - 1, nraces = SIZE(races) - 1;
	int ro, ra, ge, al, mask;

#define FACET_LO(v, n)	(((v) >= 0 && (v) < (n)) ? (v) : 0)
#define FACET_HI(v, n)	(((v) >= 0 && (v) < (n)) ? (v) + 1 : (n))
	for (ro = FACET_LO(rolenum, nroles); ro < FACET_HI(rolenum, nroles); ro++)
		for (ra = FACET_LO(racenum, nraces); ra < FACET_HI(racenum, nraces); ra++) {
			if (!(roles[ro].marace & races[ra].race_code))
				continue;
			for (ge = FACET_LO(gendnum, ROLE_GENDERS); ge < FACET_HI(gendnum, ROLE_GENDERS); ge++) {
				if (!(roles[ro].allow & races[ra].allow & genders[ge].allow & ROLE_GENDMASK))
					continue;
				mask = character_align_mask(ro, ra, ge);
				for (al = FACET_LO(alignnum, NUM_ALIGNS); al < FACET_HI(alignnum, NUM_ALIGNS); al++)
					if (mask & ALIGN_BIT(al))
						return TRUE;
			}
		}
#undef FACET_LO
#undef FACET_HI
	return FALSE;
}

boolean
validrace(int rolenum, int racenum)
{
	return (racenum >= 0 && racenum < SIZE(races) - 1
		&& character_possible(rolenum, racenum, ROLE_NONE, ROLE_NONE));
}

boolean
validdescendant(rolenum)
	int rolenum;
{
	/* Assumes validrole */
	return (rolenum >= 0 && rolenum < SIZE(roles)-1 &&
		!(roles[rolenum].malenum == PM_ANACHRONONAUT
			|| roles[rolenum].malenum == PM_EXILE
			|| roles[rolenum].malenum == PM_CAVEMAN
			|| roles[rolenum].malenum == PM_KENSEI
		));
}

/* rolepm and racepm are PM_* values, or NON_PM if not yet chosen. */
boolean
starting_pet_allowed(int rolepm, int racepm, boolean pauper)
{
	if (rolepm == PM_ANACHRONONAUT || rolepm == PM_UNDEAD_HUNTER)
		return FALSE;
	/* pauper drow healers rescue a jailed knight instead */
	if (pauper && rolepm == PM_HEALER
	    && (racepm == PM_DROW || racepm == PM_DRIDER
		|| racepm == PM_DARK_FEY_RI || racepm == PM_DOKKIMAR)
	)
		return FALSE;
	return TRUE;
}


int
randrace(int rolenum)
{
	int i, n = 0;

	for (i = 0; races[i].noun; i++)
		if (validrace(rolenum, i))
			n++;
	if (!n)		/* this role has no permitted races? */
		return rn2(SIZE(races) - 1);
	n = rn2(n);
	for (i = 0; races[i].noun; i++)
		if (validrace(rolenum, i) && !n--)
			break;
	return i;
}

int
str2race(str)
	char *str;
{
	int i, len;

	/* Is str valid? */
	if (!str || !str[0])
	    return ROLE_NONE;

	/* Match as much of str as is provided */
	len = strlen(str);
	for (i = 0; races[i].noun; i++) {
	    /* Does it match the noun? */
	    if (!strncmpi(str, races[i].noun, len))
		return i;
	    /* Or the filecode? */
	    if (!strcmpi(str, races[i].filecode))
		return i;
	}

	if ((len == 1 && (*str == '*' || *str == '@')) ||
		!strncmpi(str, randomstr, len))
	    return ROLE_RANDOM;

	/* Couldn't find anything appropriate */
	return ROLE_NONE;
}


boolean
validgend(int rolenum, int racenum, int gendnum)
{
	return (gendnum >= 0 && gendnum < ROLE_GENDERS
		&& character_possible(rolenum, racenum, gendnum, ROLE_NONE));
}

int
randgend(int rolenum, int racenum)
{
	int i, n = 0;

	for (i = 0; i < ROLE_GENDERS; i++)
		if (validgend(rolenum, racenum, i))
			n++;
	if (!n)		/* this role/race has no permitted genders? */
		return rn2(ROLE_GENDERS);
	n = rn2(n);
	for (i = 0; i < ROLE_GENDERS; i++)
		if (validgend(rolenum, racenum, i) && !n--)
			break;
	return i;
}

int
str2gend(str)
	char *str;
{
	int i, len;

	/* Is str valid? */
	if (!str || !str[0])
	    return ROLE_NONE;

	/* Match as much of str as is provided */
	len = strlen(str);
	for (i = 0; i < ROLE_GENDERS; i++) {
	    /* Does it match the adjective? */
	    if (!strncmpi(str, genders[i].adj, len))
		return i;
	    /* Or the filecode? */
	    if (!strcmpi(str, genders[i].filecode))
		return i;
	}
	if ((len == 1 && (*str == '*' || *str == '@')) ||
		!strncmpi(str, randomstr, len))
	    return ROLE_RANDOM;

	/* Couldn't find anything appropriate */
	return ROLE_NONE;
}

boolean
validalign(int rolenum, int racenum, int alignnum)
{
	return (alignnum >= 0 && alignnum < NUM_ALIGNS
		&& character_possible(rolenum, racenum, ROLE_NONE, alignnum));
}

int
randalign(int rolenum, int racenum)
{
	int i, n = 0;

	for (i = 0; i < NUM_ALIGNS; i++)
		if (validalign(rolenum, racenum, i))
			n++;
	if (!n)		/* this role/race has no permitted alignments? */
		return rn2(ROLE_ALIGNS);
	n = rn2(n);
	for (i = 0; i < NUM_ALIGNS; i++)
		if (validalign(rolenum, racenum, i) && !n--)
			break;
	return i;
}

int
str2align(str)
	char *str;
{
	int i, len;

	/* Is str valid? */
	if (!str || !str[0])
	    return ROLE_NONE;

	/* Match as much of str as is provided */
	len = strlen(str);
	for (i = 0; i < ROLE_ALIGNS; i++) {
	    /* Does it match the adjective? */
	    if (!strncmpi(str, aligns[i].adj, len))
		return i;
	    /* Or the filecode? */
	    if (!strcmpi(str, aligns[i].filecode))
		return i;
	}
	if ((len == 1 && (*str == '*' || *str == '@')) ||
		!strncmpi(str, randomstr, len))
	    return ROLE_RANDOM;

	/* Couldn't find anything appropriate */
	return ROLE_NONE;
}

/*
 * ok_role(), ok_race(), ok_gend(), ok_align(): can a legal starting character
 * be made from the given role, race, gender, and alignment?  Any of them may be
 * ROLE_NONE or ROLE_RANDOM to leave it open.
 */
boolean
ok_role(int rolenum, int racenum, int gendnum, int alignnum)
{
	return character_possible(rolenum, racenum, gendnum, alignnum);
}

boolean
ok_race(int rolenum, int racenum, int gendnum, int alignnum)
{
	return character_possible(rolenum, racenum, gendnum, alignnum);
}

boolean
ok_gend(int rolenum, int racenum, int gendnum, int alignnum)
{
	return character_possible(rolenum, racenum, gendnum, alignnum);
}

boolean
ok_align(int rolenum, int racenum, int gendnum, int alignnum)
{
	return character_possible(rolenum, racenum, gendnum, alignnum);
}

/*
 * pick_role(), pick_race(), pick_gend(), pick_align(): pick a random value of
 * the named facet that fits the other (possibly open) facets.  With
 * pickhow == PICK_RIGID, a value is returned only if it is the only one that
 * fits.  Return ROLE_NONE if there is none to return.
 */
int
pick_role(int racenum, int gendnum, int alignnum, int pickhow)
{
	int i, n = 0;

	for (i = 0; i < SIZE(roles) - 1; i++)
		if (ok_role(i, racenum, gendnum, alignnum))
			n++;
	if (n == 0 || (n > 1 && pickhow == PICK_RIGID))
		return ROLE_NONE;
	n = rn2(n);
	for (i = 0; i < SIZE(roles) - 1; i++)
		if (ok_role(i, racenum, gendnum, alignnum) && !n--)
			return i;
	return ROLE_NONE;
}

int
pick_race(int rolenum, int gendnum, int alignnum, int pickhow)
{
	int i, n = 0;

	for (i = 0; i < SIZE(races) - 1; i++)
		if (ok_race(rolenum, i, gendnum, alignnum))
			n++;
	if (n == 0 || (n > 1 && pickhow == PICK_RIGID))
		return ROLE_NONE;
	n = rn2(n);
	for (i = 0; i < SIZE(races) - 1; i++)
		if (ok_race(rolenum, i, gendnum, alignnum) && !n--)
			return i;
	return ROLE_NONE;
}

int
pick_gend(int rolenum, int racenum, int alignnum, int pickhow)
{
	int i, n = 0;

	for (i = 0; i < ROLE_GENDERS; i++)
		if (ok_gend(rolenum, racenum, i, alignnum))
			n++;
	if (n == 0 || (n > 1 && pickhow == PICK_RIGID))
		return ROLE_NONE;
	n = rn2(n);
	for (i = 0; i < ROLE_GENDERS; i++)
		if (ok_gend(rolenum, racenum, i, alignnum) && !n--)
			return i;
	return ROLE_NONE;
}

int
pick_align(int rolenum, int racenum, int gendnum, int pickhow)
{
	int i, n = 0;

	for (i = 0; i < NUM_ALIGNS; i++)
		if (ok_align(rolenum, racenum, gendnum, i))
			n++;
	if (n == 0 || (n > 1 && pickhow == PICK_RIGID))
		return ROLE_NONE;
	n = rn2(n);
	for (i = 0; i < NUM_ALIGNS; i++)
		if (ok_align(rolenum, racenum, gendnum, i) && !n--)
			return i;
	return ROLE_NONE;
}

void
rigid_role_checks()
{
    /* Some roles are limited to a single race, alignment, or gender and
     * calling this routine prior to XXX_player_selection() will help
     * prevent an extraneous prompt that actually doesn't allow
     * you to choose anything further. Note the use of PICK_RIGID which
     * causes the pick_XX() routine to return a value only if there is one
     * single possible selection, otherwise it returns ROLE_NONE.
     *
     */
    if (flags.initrole == ROLE_RANDOM) {
	/* If the role was explicitly specified as ROLE_RANDOM
	 * via -uXXXX-@ then choose the role in here to narrow down
	 * later choices. Pick a random role in this case.
	 */
	flags.initrole = pick_role(flags.initrace, flags.initgend,
					flags.initalign, PICK_RANDOM);
	if (flags.initrole < 0)
	    flags.initrole = randrole(0);
    }
    if (flags.initrole != ROLE_NONE) {
	if (flags.initrace == ROLE_NONE)
	     flags.initrace = pick_race(flags.initrole, flags.initgend,
						flags.initalign, PICK_RIGID);
	if (flags.initalign == ROLE_NONE)
	     flags.initalign = pick_align(flags.initrole, flags.initrace,
						flags.initgend, PICK_RIGID);
	if (flags.initgend == ROLE_NONE)
	     flags.initgend = pick_gend(flags.initrole, flags.initrace,
						flags.initalign, PICK_RIGID);
    }
}

#define BP_ALIGN	0
#define BP_GEND		1
#define BP_RACE		2
#define BP_ROLE		3
#define BP_DESC		4
#define NUM_BP		5

STATIC_VAR char pa[NUM_BP], post_attribs;

STATIC_OVL char *
promptsep(buf, num_post_attribs)
char *buf;
int num_post_attribs;
{
	const char *conj = "and ";
	if (num_post_attribs > 1
	    && post_attribs < num_post_attribs && post_attribs > 1)
	 	Strcat(buf, ","); 
	Strcat(buf, " ");
	--post_attribs;
	if (!post_attribs && num_post_attribs > 1) Strcat(buf, conj);
	return buf;
}

STATIC_OVL int
role_gendercount(rolenum)
int rolenum;
{
	int gendcount = 0;
	if (validrole(rolenum)) {
		if (roles[rolenum].allow & ROLE_MALE) ++gendcount;
		if (roles[rolenum].allow & ROLE_FEMALE) ++gendcount;
		if (roles[rolenum].allow & ROLE_NEUTER) ++gendcount;
	}
	return gendcount;
}

STATIC_OVL int
race_alignmentcount(racenum)
int racenum;
{
	int aligncount = 0;
	if (racenum != ROLE_NONE && racenum != ROLE_RANDOM) {
		if (races[racenum].allow & ROLE_CHAOTIC) ++aligncount;
		if (races[racenum].allow & ROLE_LAWFUL) ++aligncount;
		if (races[racenum].allow & ROLE_NEUTRAL) ++aligncount;
	}
	return aligncount;
}

char *
root_plselection_prompt(suppliedbuf, buflen, rolenum, racenum, descendantnum, gendnum, alignnum)
char *suppliedbuf;
int buflen, rolenum, racenum, descendantnum, gendnum, alignnum;
{
	int k, gendercount = 0, aligncount = 0;
	char buf[BUFSZ];
	static char err_ret[] = " character's";
	boolean donefirst = FALSE;

	if (!suppliedbuf || buflen < 1) return err_ret;

	/* initialize these static variables each time this is called */
	post_attribs = 0;
	for (k=0; k < NUM_BP; ++k)
		pa[k] = 0;
	buf[0] = '\0';
	*suppliedbuf = '\0';
	
	/* How many alignments are allowed for the desired race? */
	if (racenum != ROLE_NONE && racenum != ROLE_RANDOM)
		aligncount = race_alignmentcount(racenum);

	if (alignnum != ROLE_NONE && alignnum != ROLE_RANDOM) {
		/* if race specified, and multiple choice of alignments for it */
		if ((racenum >= 0) && (aligncount > 1)) {
			if (donefirst) Strcat(buf, " ");
			Strcat(buf, aligns[alignnum].adj);
			donefirst = TRUE;
		} else {
			if (donefirst) Strcat(buf, " ");
			Strcat(buf, aligns[alignnum].adj);
			donefirst = TRUE;
		}
	} else {
		/* if alignment not specified, but race is specified
			and only one choice of alignment for that race then
			don't include it in the later list */
		if ((((racenum != ROLE_NONE && racenum != ROLE_RANDOM) &&
			ok_race(rolenum, racenum, gendnum, alignnum))
		      && (aligncount > 1))
		     || (racenum == ROLE_NONE || racenum == ROLE_RANDOM)) {
			pa[BP_ALIGN] = 1;
			post_attribs++;
		}
	}
	/* <your lawful> */

	/* How many genders are allowed for the desired role? */
	if (validrole(rolenum))
		gendercount = role_gendercount(rolenum);

	if (gendnum != ROLE_NONE  && gendnum != ROLE_RANDOM) {
		if (validrole(rolenum)) {
		     /* if role specified, and multiple choice of genders for it,
			and name of role itself does not distinguish gender */
			if ((rolenum != ROLE_NONE) && (gendercount > 1)
						&& !roles[rolenum].name.f) {
				if (donefirst) Strcat(buf, " ");
				Strcat(buf, genders[gendnum].adj);
				donefirst = TRUE;
			}
	        } else {
			if (donefirst) Strcat(buf, " ");
	        	Strcat(buf, genders[gendnum].adj);
			donefirst = TRUE;
	        }
	} else {
		/* if gender not specified, but role is specified
			and only one choice of gender then
			don't include it in the later list */
		if ((validrole(rolenum) && (gendercount > 1)) || !validrole(rolenum)) {
			pa[BP_GEND] = 1;
			post_attribs++;
		}
	}
	/* <your lawful female> */

	if (racenum != ROLE_NONE && racenum != ROLE_RANDOM) {
		if (validrole(rolenum) && ok_race(rolenum, racenum, gendnum, alignnum)) {
			if (donefirst) Strcat(buf, " "); 
			Strcat(buf, (rolenum == ROLE_NONE) ?
				races[racenum].noun :
				races[racenum].adj);
			donefirst = TRUE;
		} else if (!validrole(rolenum)) {
			if (donefirst) Strcat(buf, " ");
			Strcat(buf, races[racenum].noun);
			donefirst = TRUE;
		} else {
			pa[BP_RACE] = 1;
			post_attribs++;
		}
	} else {
		pa[BP_RACE] = 1;
		post_attribs++;
	}

	/* <your lawful female gnomish> || <your lawful female gnome> */
	if (descendantnum > 0) {
		if (donefirst) Strcat(buf, " ");
		Strcat(buf, "descendant");
		donefirst = TRUE;
	} else if (descendantnum < 0) { // if zeroed, pretend it doesn't exist
		pa[BP_DESC] = 1;
		post_attribs++;
	}

	/* <your lawful female gnomish descendant> || <your lawful female gnome descendant> */
	if (validrole(rolenum)) {
		if (donefirst) Strcat(buf, " ");
		if (gendnum != ROLE_NONE) {
		    if (gendnum == 1  && roles[rolenum].name.f)
			Strcat(buf, roles[rolenum].name.f);
		    else
  			Strcat(buf, roles[rolenum].name.m);
		} else {
			if (roles[rolenum].name.f) {
				Strcat(buf, roles[rolenum].name.m);
				Strcat(buf, "/");
				Strcat(buf, roles[rolenum].name.f);
			} else 
				Strcat(buf, roles[rolenum].name.m);
		}
		donefirst = TRUE;
	} else if (rolenum == ROLE_NONE) {
		pa[BP_ROLE] = 1;
		post_attribs++;
	}
	
	if ((racenum == ROLE_NONE || racenum == ROLE_RANDOM) && !validrole(rolenum)) {
		if (donefirst) Strcat(buf, " ");
		Strcat(buf, "character");
		donefirst = TRUE;
	}
	/* <your lawful female gnomish cavewoman> || <your lawful female gnome>
	 *    || <your lawful female character>
	 */
	if (buflen > (int) (strlen(buf) + 1)) {
		Strcpy(suppliedbuf, buf);
		return suppliedbuf;
	} else
		return err_ret;
}

char *
build_plselection_prompt(buf, buflen, rolenum, racenum, descendantnum, gendnum, alignnum)
char *buf;
int buflen, rolenum, racenum, descendantnum, gendnum, alignnum;
{
	const char *defprompt = "Shall I pick a character for you? [ynq] ";
	int num_post_attribs = 0;
	char tmpbuf[BUFSZ];
	
	if (buflen < QBUFSZ)
		return (char *)defprompt;

	Strcpy(tmpbuf, "Shall I pick ");
	if (racenum != ROLE_NONE || validrole(rolenum))
		Strcat(tmpbuf, "your ");
	else {
		Strcat(tmpbuf, "a ");
	}
	/* <your> */

	(void)  root_plselection_prompt(eos(tmpbuf), buflen - strlen(tmpbuf),
					rolenum, racenum, descendantnum, gendnum, alignnum);
	Sprintf(buf, "%s", s_suffix(tmpbuf));

	/* buf should now be:
	 * < your lawful female gnomish cavewoman's> || <your lawful female gnome's>
	 *    || <your lawful female character's>
	 *
         * Now append the post attributes to it
	 */

	num_post_attribs = post_attribs;
	if (post_attribs) {
		if (pa[BP_RACE]) {
			(void) promptsep(eos(buf), num_post_attribs);
			Strcat(buf, "race");
		}
		if (pa[BP_ROLE]) {
			(void) promptsep(eos(buf), num_post_attribs);
			Strcat(buf, "role");
		}
		if (pa[BP_GEND]) {
			(void) promptsep(eos(buf), num_post_attribs);
			Strcat(buf, "gender");
		}
		if (pa[BP_ALIGN]) {
			(void) promptsep(eos(buf), num_post_attribs);
			Strcat(buf, "alignment");
		}
		if (pa[BP_DESC]) {
			(void) promptsep(eos(buf), num_post_attribs);
			Strcat(buf, "inheritance");
		}
	}
	Strcat(buf, " for you? [ynq] ");
	return buf;
}

#undef BP_ALIGN
#undef BP_GEND
#undef BP_RACE
#undef BP_ROLE
#undef BP_DESC
#undef NUM_BP

void
plnamesuffix()
{
	char *sptr, *eptr;
	int i;

	/* Look for tokens delimited by '-' */
	if ((eptr = index(plname, '-')) != (char *) 0)
	    *eptr++ = '\0';
	while (eptr) {
	    /* Isolate the next token */
	    sptr = eptr;
	    if ((eptr = index(sptr, '-')) != (char *)0)
		*eptr++ = '\0';

	    /* Try to match it to something */
	    if ((i = str2role(sptr)) != ROLE_NONE)
		flags.initrole = i;
	    else if ((i = str2race(sptr)) != ROLE_NONE)
		flags.initrace = i;
	    else if ((i = str2gend(sptr)) != ROLE_NONE)
		flags.initgend = i;
	    else if ((i = str2align(sptr)) != ROLE_NONE)
		flags.initalign = i;
	}
	if(!plname[0]) {
	    askname();
	    plnamesuffix();
	}

	/* commas in the plname confuse the record file, convert to spaces */
	for (sptr = plname; *sptr; sptr++) {
		if (*sptr == ',') *sptr = ' ';
	}
}


/* character facets, in the order they are chosen */
#define RS_ROLE		0
#define RS_RACE		1
#define RS_GENDER	2
#define RS_ALGNMNT	3
#define RS_BACKGRND	4
#define NUM_RS		5
/* menu identifier for a "pick <facet> first" entry */
#define RS_menu_arg(x)	(ROLE_RANDOM - ((x) + 1))

#define ROLE flags.initrole
#define RACE flags.initrace
#define GEND flags.initgend
#define ALGN flags.initalign
#define DESC flags.descendant

/* background options, as bits of the background facet's value */
#define BG_DESCEND	0x1
#define BG_PAUPER	0x2
#define BG_NUDIST	0x4
#define BG_BLIND	0x8
#define BG_PETLESS	0x10

/* flags.descendant as last chosen, kept while the background is re-chosen */
STATIC_VAR int plsel_last_desc;
/* preferred_pet when not petless */
STATIC_VAR char plsel_pettype;

STATIC_DCL int *plsel_facet_ptr(int);
STATIC_DCL void plsel_clear_facet(int);
STATIC_DCL int plsel_facet_size(int);
STATIC_DCL const char *plsel_value_name(int, int);
STATIC_DCL boolean plsel_facet_pending(int);
STATIC_DCL boolean plsel_facet_ok(int, int);
STATIC_DCL int plsel_random_value(int);
STATIC_DCL int plsel_background(void);
STATIC_DCL void plsel_set_value(int, int);
STATIC_DCL const char *plsel_forced_value(int, int *);
STATIC_DCL void plsel_fill_forced(void);
STATIC_DCL winid plsel_startmenu(void);
STATIC_DCL void plsel_add_choices(winid, int);
STATIC_DCL void plsel_add_extras(winid, int);
STATIC_DCL int plsel_menu_choice(winid, const char *, int);
STATIC_DCL int plsel_choose_background(void);
STATIC_DCL int plsel_choose(int, boolean);

STATIC_OVL int *
plsel_facet_ptr(int facet)
{
	switch (facet) {
	case RS_ROLE:		return &ROLE;
	case RS_RACE:		return &RACE;
	case RS_GENDER:		return &GEND;
	case RS_ALGNMNT:	return &ALGN;
	default:		return &DESC;
	}
}

STATIC_OVL void
plsel_clear_facet(int facet)
{
	if (facet == RS_BACKGRND && DESC >= 0)
		plsel_last_desc = DESC;
	*plsel_facet_ptr(facet) = ROLE_NONE;
}

STATIC_OVL int
plsel_facet_size(int facet)
{
	switch (facet) {
	case RS_ROLE:		return SIZE(roles) - 1;
	case RS_RACE:		return SIZE(races) - 1;
	case RS_GENDER:		return ROLE_GENDERS;
	case RS_ALGNMNT:	return NUM_ALIGNS;
	default:		return 0;	/* background is a set of options */
	}
}

/* menu label for one value of a single-valued facet */
STATIC_OVL const char *
plsel_value_name(int facet, int value)
{
	static char rolenamebuf[QBUFSZ];

	switch (facet) {
	case RS_ROLE:
		if (GEND == 1 && roles[value].name.f) {
			Strcpy(rolenamebuf, roles[value].name.f);
		} else {
			Strcpy(rolenamebuf, roles[value].name.m);
			if (GEND < 0 && roles[value].name.f) {
				Strcat(rolenamebuf, "/");
				Strcat(rolenamebuf, roles[value].name.f);
			}
		}
		return an(rolenamebuf);
	case RS_RACE:
		return races[value].noun;
	case RS_GENDER:
		return genders[value].adj;
	default:
		return aligns[value].adj;
	}
}

/* Does a facet have no value, or one that doesn't fit the facets before it? */
STATIC_OVL boolean
plsel_facet_pending(int facet)
{
	switch (facet) {
	case RS_ROLE:
		return ROLE < 0;
	case RS_RACE:
		return !validrace(ROLE, RACE);
	case RS_GENDER:
		return !validgend(ROLE, RACE, GEND);
	case RS_ALGNMNT:
		return (ALGN < 0 || ALGN >= NUM_ALIGNS
			|| !character_possible(ROLE, RACE, GEND, ALGN));
	default:
		return DESC < 0 || (DESC > 0 && ROLE >= 0 && !validdescendant(ROLE));
	}
}

/* Does value fit the other facets chosen so far? */
STATIC_OVL boolean
plsel_facet_ok(int facet, int value)
{
	switch (facet) {
	case RS_ROLE:		return character_possible(value, RACE, GEND, ALGN)
					&& (DESC <= 0 || validdescendant(value));
	case RS_RACE:		return character_possible(ROLE, value, GEND, ALGN);
	case RS_GENDER:		return character_possible(ROLE, RACE, value, ALGN);
	case RS_ALGNMNT:	return character_possible(ROLE, RACE, GEND, value);
	default:		return TRUE;
	}
}

/* A random value for a facet, compatible with the other facets if possible.
 * A random background declines inheritance and leaves the other background
 * options as they are. */
STATIC_OVL int
plsel_random_value(int facet)
{
	static const char *const facetnames[] = { "role", "race", "gender", "alignment" };
	int i, n = 0, k = 0;

	if (facet == RS_BACKGRND)
		return plsel_background() & ~BG_DESCEND;

	for (i = 0; i < plsel_facet_size(facet); i++)
		if (plsel_facet_ok(facet, i) && !rn2(++n))
			k = i;
	if (n > 0)
		return k;

	/* nothing fits every facet; respect only the role (and race) */
	pline("Incompatible %s!", facetnames[facet]);
	switch (facet) {
	case RS_ROLE:
		return randrole(0);
	case RS_RACE:
		return randrace(ROLE);
	case RS_GENDER:
		return randgend(ROLE, RACE);
	default:
		return randalign(ROLE, RACE);
	}
}

/* The current background options, as a mask of BG_* bits. */
STATIC_OVL int
plsel_background(void)
{
	return ((DESC > 0) ? BG_DESCEND : 0)
		| (u.uroleplay.pauper ? BG_PAUPER : 0)
		| (u.uroleplay.nudist ? BG_NUDIST : 0)
		| (u.uroleplay.blind ? BG_BLIND : 0)
		| ((preferred_pet == 'n') ? BG_PETLESS : 0);
}

/* Set a facet to value; for the background, value is a mask of BG_* bits. */
STATIC_OVL void
plsel_set_value(int facet, int value)
{
	if (facet != RS_BACKGRND) {
		*plsel_facet_ptr(facet) = value;
		return;
	}
	DESC = (value & BG_DESCEND) ? 1 : 0;
	u.uroleplay.pauper = (value & BG_PAUPER) ? TRUE : FALSE;
	u.uroleplay.nudist = (value & BG_NUDIST) ? TRUE : FALSE;
	u.uroleplay.blind = (value & BG_BLIND) ? TRUE : FALSE;
	preferred_pet = (value & BG_PETLESS) ? 'n' : plsel_pettype;
}

/* If the facets chosen so far that come before facet in the order role, race,
 * gender, alignment leave only one possible value for facet, return the name
 * of the earliest of them that forces it and set *forced to the forced value;
 * otherwise return NULL. */
STATIC_OVL const char *
plsel_forced_value(int facet, int *forced)
{
	static const char *const facetnames[] = { "role", "race", "gender", "alignment" };
	int vals[4], f, i, n, k = 0;

	if (facet == RS_ROLE || facet == RS_BACKGRND)
		return (const char *) 0;
	for (f = RS_ROLE; f <= RS_ALGNMNT; f++)
		vals[f] = ROLE_NONE;
	for (f = RS_ROLE; f < facet; f++) {
		if (*plsel_facet_ptr(f) < 0)
			continue;
		vals[f] = *plsel_facet_ptr(f);
		for (i = n = 0; i < plsel_facet_size(facet); i++) {
			vals[facet] = i;
			if (character_possible(vals[RS_ROLE], vals[RS_RACE], vals[RS_GENDER], vals[RS_ALGNMNT]))
				n++, k = i;
		}
		vals[facet] = ROLE_NONE;
		if (n == 1) {
			*forced = k;
			return facetnames[f];
		}
	}
	return (const char *) 0;
}

/* Set each unchosen facet whose value is forced by the facets before it. */
STATIC_OVL void
plsel_fill_forced(void)
{
	int f, forced;

	for (f = RS_RACE; f <= RS_ALGNMNT; f++)
		if (*plsel_facet_ptr(f) == ROLE_NONE && plsel_forced_value(f, &forced))
			*plsel_facet_ptr(f) = forced;
}

/* Fill in forced facets, then start a menu headed by the character chosen so
 * far. */
STATIC_OVL winid
plsel_startmenu(void)
{
	static const struct {
		int bit;
		const char *name;
	} bgnames[] = {
		{ BG_BLIND, "blind" },
		{ BG_NUDIST, "nudist" },
		{ BG_PAUPER, "pauper" },
		{ BG_PETLESS, "petless" },
		{ BG_DESCEND, "descendant" },
	};
	char qbuf[BUFSZ], bgbuf[BUFSZ];
	const char *rolename;
	winid win;
	anything any;
	int i, bg;

	plsel_fill_forced();

	rolename = (ROLE < 0) ? "<role>"
		: (GEND == 1 && roles[ROLE].name.f) ? roles[ROLE].name.f
		: roles[ROLE].name.m;
	if (!plname[0] || ROLE < 0 || RACE < 0 || GEND < 0 || ALGN < 0) {
		/* "<role> <race> <gender> <alignment>" */
		Sprintf(qbuf, "%.20s %.20s %.20s %.20s", rolename,
			(RACE < 0) ? "<race>" : races[RACE].noun,
			(GEND < 0) ? "<gender>" : genders[GEND].adj,
			(ALGN < 0) ? "<alignment>" : aligns[ALGN].adj);
	} else {
		/* "<name> the <alignment> <gender> <race> <role>" */
		Sprintf(qbuf, "%.20s the %.20s %.20s %.20s %.20s", plname,
			aligns[ALGN].adj, genders[GEND].adj, races[RACE].adj, rolename);
	}
	/* "backgrounds: blind, descendant" */
	bgbuf[0] = '\0';
	bg = plsel_background();
	for (i = 0; i < SIZE(bgnames); i++)
		if (bg & bgnames[i].bit)
			Sprintf(eos(bgbuf), "%s%s", bgbuf[0] ? ", " : "backgrounds: ", bgnames[i].name);

	win = create_nhwindow(NHW_MENU);
	start_menu(win);
	any.a_void = 0;
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, qbuf, MENU_UNSELECTED);
	if (bgbuf[0])
		add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, bgbuf, MENU_UNSELECTED);
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, "", MENU_UNSELECTED);
	return win;
}

/* Add an entry for each value of a facet that fits the other facets. */
STATIC_OVL void
plsel_add_choices(winid win, int facet)
{
	anything any;
	int value, size = plsel_facet_size(facet);
	char thisch, lastch = 0, used[BUFSZ];

	used[0] = '\0';

	any.a_void = 0;
	for (value = 0; value < size; value++) {
		if (!plsel_facet_ok(facet, value))
			continue;
		switch (facet) {
		case RS_ROLE:
			thisch = lowc(roles[value].name.m[0]);
			if (thisch == lastch)
				thisch = highc(thisch);
			lastch = thisch;
			break;
		case RS_RACE:
			thisch = races[value].lettercode;
			break;
		case RS_GENDER:
			thisch = genders[value].adj[0];
			break;
		default:
			thisch = aligns[value].adj[0];
			break;
		}
		if (index(used, thisch))
			thisch = highc(thisch);
		Sprintf(eos(used), "%c", thisch);
		any.a_int = value + 1;	/* must be non-zero */
		add_menu(win, NO_GLYPH, &any, thisch, 0, ATR_NONE,
			plsel_value_name(facet, value), MENU_UNSELECTED);
	}
}

/* Add a preselected Random entry (unless facet is the background), the
 * "pick <other facet> first" entries, and Quit. */
STATIC_OVL void
plsel_add_extras(winid win, int facet)
{
	static const char *const facetnames[] = { "role", "race", "gender", "alignment" };
	static const char facetletters[] = { '?', '/', '"', '[', '&' };
	anything any;
	char buf[BUFSZ];
	const char *forcer;
	int f, forced;

	if (facet != RS_BACKGRND) {
		any.a_int = ROLE_RANDOM;
		add_menu(win, NO_GLYPH, &any, '*', 0, ATR_NONE, "Random", MENU_SELECTED);
	}
	any.a_void = 0;
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, "", MENU_UNSELECTED);

	for (f = RS_ROLE; f < NUM_RS; f++) {
		if (f == facet)
			continue;
		if (f == RS_BACKGRND) {
			any.a_int = RS_menu_arg(f);
			add_menu(win, NO_GLYPH, &any, facetletters[f], 0, ATR_NONE,
				(DESC >= 0) ? "Change background first" : "Pick background first",
				MENU_UNSELECTED);
		} else if ((forcer = plsel_forced_value(f, &forced)) != 0) {
			/* indent to suggest a grayed-out entry */
			Sprintf(buf, "    %s forces %s", forcer, plsel_value_name(f, forced));
			any.a_void = 0;
			add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, buf, MENU_UNSELECTED);
		} else {
			Sprintf(buf, "Pick %s%s first",
				(*plsel_facet_ptr(f) >= 0) ? "another " : "", facetnames[f]);
			any.a_int = RS_menu_arg(f);
			add_menu(win, NO_GLYPH, &any, facetletters[f], 0, ATR_NONE, buf, MENU_UNSELECTED);
		}
	}

	any.a_int = ROLE_NONE;
	add_menu(win, NO_GLYPH, &any, 'q', 0, ATR_NONE, "Quit", MENU_UNSELECTED);
}

/* Finish and display a pick-one menu whose entry identified by presel is
 * preselected, then destroy it.  Returns the identifier of the chosen entry,
 * or ROLE_NONE if the menu was cancelled. */
STATIC_OVL int
plsel_menu_choice(winid win, const char *title, int presel)
{
	menu_item *selected = 0;
	int n, choice;

	end_menu(win, title);
	n = select_menu(win, PICK_ONE, &selected);
	/*
	 * PICK_ONE with a preselected entry depends on the window port:
	 *  n == -1 -- cancelled;
	 *  n ==  0 -- accepted the preselected entry, either by toggling
	 *             it off (tty) or with <return> (curses);
	 *  n ==  1 -- the entry picked;
	 *  n ==  2 -- (tty) the preselected entry and the one picked.
	 */
	if (n > 0) {
		choice = selected[0].item.a_int;
		if (n > 1 && choice == presel)
			choice = selected[1].item.a_int;
	} else {
		choice = (n == 0) ? presel : ROLE_NONE;
	}
	if (selected)
		free((genericptr_t) selected);
	destroy_nhwindow(win);
	return choice;
}

/* Let the player choose any number of background options from a menu.
 * Returns the options chosen as a mask of BG_* bits, ROLE_NONE if the player
 * quit, or RS_menu_arg(f) if the player asked to choose facet f first. */
STATIC_OVL int
plsel_choose_background(void)
{
	static const struct {
		int bit;
		char let;
		const char *desc;
	} bgopts[] = {
		{ BG_BLIND, 'b', "blind: start blind; regaining sight breaks the conduct" },
		{ BG_NUDIST, 'n', "nudist: start without armor; wearing any breaks the conduct" },
		{ BG_PAUPER, 'p', "pauper: start with no items (implies nudist)" },
		{ BG_PETLESS, 't', "petless: start without a pet" },
		{ BG_DESCEND, 'd', "descendant: start with an heirloom artifact, but low stats and dangerous foes" },
	};
	/* menu identifier for Done; must differ from every BG_* bit */
	const int done = 0x100;
	char buf[BUFSZ];
	anything any;
	winid win;
	int i, choice, bg = plsel_background();
	int rolepm = (ROLE >= 0) ? roles[ROLE].malenum : NON_PM;
	int racepm = (RACE >= 0) ? races[RACE].malenum : NON_PM;
	boolean can_inherit = FALSE;

	/* default to the descendant choice made the last time through */
	if (DESC < 0 && plsel_last_desc > 0)
		bg |= BG_DESCEND;

	/* inheritance is open if some role that fits the other facets allows it */
	for (i = 0; i < SIZE(roles) - 1; i++)
		if ((ROLE < 0 || i == ROLE) && validdescendant(i)
		    && character_possible(i, RACE, GEND, ALGN)
		)
			can_inherit = TRUE;
	if (!can_inherit)
		bg &= ~BG_DESCEND;

	for (;;) {
		win = plsel_startmenu();
		for (i = 0; i < SIZE(bgopts); i++) {
			if (bgopts[i].bit == BG_DESCEND && !can_inherit) {
				/* indent to suggest a grayed-out entry */
				any.a_void = 0;
				add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE,
					"    role prevents inheritance", MENU_UNSELECTED);
				continue;
			}
			if (bgopts[i].bit == BG_PETLESS
			    && !starting_pet_allowed(rolepm, racepm, (bg & BG_PAUPER) != 0)
			) {
				Sprintf(buf, "    %s prevents a starting pet",
					starting_pet_allowed(rolepm, racepm, FALSE) ? "pauper" : "role");
				any.a_void = 0;
				add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, buf, MENU_UNSELECTED);
				continue;
			}
			Sprintf(buf, "[%c] %s", (bg & bgopts[i].bit) ? 'X' : ' ', bgopts[i].desc);
			any.a_int = bgopts[i].bit;
			add_menu(win, NO_GLYPH, &any, bgopts[i].let, 0, ATR_NONE, buf, MENU_UNSELECTED);
		}
		any.a_int = done;
		add_menu(win, NO_GLYPH, &any, '*', 0, ATR_NONE, "Done", MENU_SELECTED);
		plsel_add_extras(win, RS_BACKGRND);
		choice = plsel_menu_choice(win, "Pick any background options", done);
		if (choice == done)
			return bg;
		if (choice < 0)
			return choice;	/* quit, or "pick <f> first" */
		bg ^= choice;
	}
}

/* Choose a value for a facet.  Returns the value, ROLE_NONE if the player quit, or
 * RS_menu_arg(f) if the player asked to choose facet f first. */
STATIC_OVL int
plsel_choose(int facet, boolean random_mode)
{
	static const char *const titles[NUM_RS] = {
		"Pick a role or profession",
		"Pick a race or species",
		"Pick a gender or sex",
		"Pick an alignment or creed",
	};
	int i, n = 0, k = 0, choice, forced;
	winid win;

	if (random_mode || *plsel_facet_ptr(facet) == ROLE_RANDOM)
		return plsel_random_value(facet);
	if (facet == RS_BACKGRND)
		return plsel_choose_background();

	for (i = 0; i < plsel_facet_size(facet); i++)
		if (plsel_facet_ok(facet, i))
			n++, k = i;
	if (n == 0)
		return plsel_random_value(facet);
	/* only skip the menu if earlier facets force the value; if later ones
	 * do, the menu is where the player can go back and change them */
	if (n == 1 && plsel_forced_value(facet, &forced))
		return k;

	win = plsel_startmenu();
	plsel_add_choices(win, facet);
	plsel_add_extras(win, facet);
	choice = plsel_menu_choice(win, titles[facet], ROLE_RANDOM);
	if (choice == ROLE_RANDOM)
		return plsel_random_value(facet);
	return (choice > 0) ? choice - 1 : choice;
}

STATIC_OVL char
plsel_startgame_curses(void){
	char pbuf[QBUFSZ];
	char *prompt = build_plselection_prompt(pbuf, QBUFSZ, ROLE, RACE, DESC, GEND, ALGN);
	menu_item *selected;
	winid win;
	anything any;
	any.a_void = 0;
	int n = 0;

	win = create_nhwindow(NHW_MENU);
	start_menu(win);
	any.a_int = 1;
	add_menu(win, NO_GLYPH, &any, 'y', 0, ATR_NONE, "yes", MENU_UNSELECTED);

	any.a_int = 2;
	add_menu(win, NO_GLYPH, &any, 'n', 0, ATR_NONE, "no", MENU_UNSELECTED);

	any.a_int = 3;
	add_menu(win, NO_GLYPH, &any, 'a', 0, ATR_NONE, "yes and start without confirming", MENU_UNSELECTED);

	any.a_int = 4;
	add_menu(win, NO_GLYPH, &any, 'q', 0, ATR_NONE, "quit", MENU_UNSELECTED);
	end_menu(win, prompt);

	n = select_menu(win, PICK_ONE, &selected);
	destroy_nhwindow(win);

	/* y: pick randomly, then confirm; n: choose from menus;
		* a: pick randomly and start without confirming; q: quit */
	if(n > 0){
		return (selected[0].item.a_int == 1) ? 'y' : (selected[0].item.a_int == 2) ? 'n' : (selected[0].item.a_int == 3) ? 'a' : 'q';
	} else {
		return 'q';
	}
}

STATIC_OVL char
plsel_startgame_tty(void){
	char pbuf[QBUFSZ];
	char *prompt = build_plselection_prompt(pbuf, QBUFSZ, ROLE, RACE, DESC, GEND, ALGN);
	char *p;

	/* strip "[ynq] "; yn_function() shows the choices, including 'a' */
	if ((p = rindex(prompt, '[')) != 0) {
		while (p > prompt && p[-1] == ' ')
			p--;
		*p = '\0';
	}
	/* y: pick randomly, then confirm; n: choose from menus;
		* a: pick randomly and start without confirming; q: quit */
	return yn_function(prompt, ynaqchars, 'y');
}

/* Let the player choose the character's role, race, gender, alignment, and
 * background, setting flags.initrole, initrace, initgend, initalign, and
 * descendant, u.uroleplay's pauper, nudist, and blind, and preferred_pet.
 * Values already set (by options or the name suffix) are kept if valid; the
 * background counts as set if descendant is.  Returns FALSE if the player chose
 * to quit. */
boolean
genl_player_setup(void)
{
	char pick4u = 'n', pbuf[QBUFSZ];
	boolean picksomething, random_mode;
	int facet, f, choice;
	winid win;
	anything any;

	/*Hackish solution to mysterious crashes*/
	youmonst.data = &mons[PM_HUMAN];
	plsel_last_desc = ROLE_NONE;
	plsel_pettype = (preferred_pet == 'n') ? '\0' : preferred_pet;

	/* skip the final confirmation if everything was specified in advance;
	 * facets forced by plsel_fill_forced() below still count as picked */
	picksomething = (ROLE == ROLE_NONE || RACE == ROLE_NONE || GEND == ROLE_NONE
		|| ALGN == ROLE_NONE || DESC == ROLE_NONE);

	/* prevent unnecessary prompting for facets the others force */
	plsel_fill_forced();

	if (!flags.randomall
	    && (ROLE == ROLE_NONE || RACE == ROLE_NONE || GEND == ROLE_NONE || ALGN == ROLE_NONE)
	) {
		if (strncmpi("curses", windowprocs.name, 6) == 0) {
			pick4u = plsel_startgame_curses();
		} else if (strncmpi("tty", windowprocs.name, 3) == 0) {
			pick4u = plsel_startgame_tty();
		} else {
			/* default to tty behavior for other window ports */
			pick4u = plsel_startgame_tty();
		}

		if (pick4u != 'y' && pick4u != 'n' && pick4u != 'a')
			return FALSE;
	}
	random_mode = (pick4u == 'y' || pick4u == 'a' || flags.randomall);

	for (;;) {
		facet = RS_ROLE;
		do {
			if (plsel_facet_pending(facet)) {
				choice = plsel_choose(facet, random_mode);
				if (choice == ROLE_NONE)
					return FALSE;
				for (f = RS_ROLE; f < NUM_RS; f++)
					if (choice == RS_menu_arg(f))
						break;
				if (f < NUM_RS) {
					/* "pick <f> first": both facets are re-chosen, f first */
					plsel_clear_facet(facet);
					plsel_clear_facet(f);
					facet = f;
					continue;
				}
				plsel_set_value(facet, choice);
			}
			for (facet = RS_ROLE; facet < NUM_RS && !plsel_facet_pending(facet); facet++)
				;
		} while (facet < NUM_RS);

		if (!picksomething || pick4u == 'a' || flags.randomall)
			return TRUE;

		win = plsel_startmenu();
		any.a_int = 1;
		add_menu(win, NO_GLYPH, &any, 'y', 0, ATR_NONE, "Yes; start game", MENU_SELECTED);
		any.a_int = 2;
		add_menu(win, NO_GLYPH, &any, 'n', 0, ATR_NONE, "No; choose character again", MENU_UNSELECTED);
		any.a_int = ROLE_NONE;
		add_menu(win, NO_GLYPH, &any, 'q', 0, ATR_NONE, "Quit", MENU_UNSELECTED);
		choice = plsel_menu_choice(win, "Is this ok? [ynq]", 1);
		if (choice == 1)
			return TRUE;
		if (choice != 2)
			return FALSE;

		/* start over from menus, discarding even pre-specified facets */
		pick4u = 'n';
		random_mode = FALSE;
		for (f = RS_ROLE; f < NUM_RS; f++)
			plsel_clear_facet(f);
		plsel_last_desc = ROLE_NONE;
		plsel_set_value(RS_BACKGRND, 0);
		DESC = ROLE_NONE;
	}
}

#undef ROLE
#undef RACE
#undef GEND
#undef ALGN
#undef DESC
#undef RS_ROLE
#undef RS_RACE
#undef RS_GENDER
#undef RS_ALGNMNT
#undef RS_BACKGRND
#undef BG_DESCEND
#undef BG_PAUPER
#undef BG_NUDIST
#undef BG_BLIND
#undef BG_PETLESS
#undef NUM_RS
#undef RS_menu_arg

/* Return encoded strength str raised by pts whole points. */
STATIC_OVL int
str_add_points(int str, int pts)
{
	int fifths;

	/* convert to fifths of a point on a linear scale: 25 fractional points
	 * (18/xx) count as one whole point, and 18/** -> 19 is one whole point
	 */
	if (str <= 18)
		fifths = str*5;
	else if (str <= STR18(100))
		fifths = 18*5 + (str - 18);
	else
		fifths = 22*5 + (str - STR18(100))*5;

	fifths += pts*5;

	if (fifths <= 18*5)
		return fifths/5;
	else if (fifths <= 22*5)
		return 18 + (fifths - 18*5);
	else	/* partial points past 18/** round down */
		return STR18(100) + (fifths - 22*5)/5;
}

/*
 *	Special setup modifications here:
 *
 *	Unfortunately, this is going to have to be done
 *	on each newgame or restore, because you lose the permonst mods
 *	across a save/restore.  :-)
 *
 *	1 - The Rogue Leader is the Tourist Nemesis.
 *	2 - Priests start with a random alignment - convert the leader and
 *	    guardians here.
 *	3 - Elves can have one of two different leaders, but can't work it
 *	    out here because it requires hacking the level file data (see
 *	    sp_lev.c).
 *
 * This code also replaces quest_init().
 */
void
role_init(newgame)
int newgame;
{
	int alignmnt;

	/* Strip the role letter out of the player name.
	 * This is included for backwards compatibility.
	 */
	plnamesuffix();

	/* Check for a valid role.  Try flags.initrole first. */
	if (!validrole(flags.initrole) && newgame) {
	    /* Try the player letter second */
	    if ((flags.initrole = str2role(pl_character)) < 0)
	    	/* None specified; pick a random role */
	    	flags.initrole = randrole(0);
	}

	/* We now have a valid role index.  Copy the role name back. */
	/* This should become OBSOLETE */
	Strcpy(pl_character, roles[flags.initrole].name.m);
	pl_character[PL_CSIZ-1] = '\0';

	/* Check for a valid race */
	if (!validrace(flags.initrole, flags.initrace) && newgame)
	    flags.initrace = randrace(flags.initrole);

	/* Check for a valid gender.  If new game, check both initgend
	 * and female.  On restore, assume flags.female is correct. */
	if (flags.pantheon == -1 && newgame) {	/* new game */
	    if (!validgend(flags.initrole, flags.initrace, flags.female))
		flags.female = !flags.female;
	}
	if (!validgend(flags.initrole, flags.initrace, flags.initgend) && newgame)
	    /* Note that there is no way to check for an unspecified gender. */
	    flags.initgend = flags.female;

	/* Check for a valid alignment */
	if (newgame && !(flags.initalign >= 0 && flags.initalign < NUM_ALIGNS
	    && character_possible(flags.initrole, flags.initrace, flags.initgend, flags.initalign))
	) {
	    /* Pick a random alignment */
	    flags.initalign = pick_align(flags.initrole, flags.initrace, flags.initgend, PICK_RANDOM);
	    if (flags.initalign < 0)
		flags.initalign = randalign(flags.initrole, flags.initrace);
	}
	alignmnt = aligns[flags.initalign].value;

	/* Initialize urole and urace */
	urole = roles[flags.initrole];
	urace = races[flags.initrace];
	if(Role_if(PM_ANACHRONONAUT)){
		if(Race_if(PM_DROW))
			urace = myrkalfr;
		if(Race_if(PM_CLOCKWORK_AUTOMATON)){
			urole.filecode = "And";
			urace = android;
			if(newgame){
				quest_status.got_quest = TRUE;
				quest_status.leader_is_dead = TRUE;
				flags.questprogress = 1;
			}
		}
	}
	else if(Role_if(PM_KNIGHT) && Race_if(PM_SILVERMAN)){
		urace = silverknight;
	}
	else if(Role_if(PM_HEALER) && Race_if(PM_TIEFLING)){
		urace = drow_tiefling;
	}
	else if(Role_if(PM_HEALER) && Race_if(PM_AASIMAR)){
		urace = aasimar_drow;
	}
	else if(Race_if(PM_GITH)){
		if(flags.initalign == INITALIGN_LAWFUL){
			//Lawful
			urace = githyanki;
		}
		else if(flags.initalign == INITALIGN_CHAOTIC){
			//Chaotice
			urace = githzerai;
		}
	}

	if(Race_if(PM_HALF_DRAGON) && Humanoid_half_dragon(urole.malenum)){
		urace.attrmax[A_DEX] = 18;
	}

	if(Role_if(PM_VALKYRIE)){
		int i;
		for(i = 0; i < A_MAX; i++){
			if(i == A_STR){
				if(urace.attrmax[i] < STR19(25))
					urace.attrmax[i] = min(str_add_points(urace.attrmax[i], 2), STR19(25));
			}
			else if(urace.attrmax[i] < 25){
				urace.attrmax[i] = min(urace.attrmax[i] + 2, 25);
			}
		}
	}

	/* Fix up the god names */
	if (flags.pantheon == -1) {		/* new game */
	    flags.pantheon = flags.initrole;	/* use own gods */
	    while ((!roles[flags.pantheon].lgod || 	/* unless they're missing */
					(!Role_if(PM_UNDEAD_HUNTER) && philosophy_index(roles[flags.pantheon].lgod)))
			&& !(Race_if(PM_DROW) && !Role_if(PM_ANACHRONONAUT))
			&& !(Race_if(PM_ELF) && !Role_if(PM_ANACHRONONAUT))
			&& !Role_if(PM_EXILE)
		) flags.pantheon = randrole(0);
	    flags.panLgod = flags.pantheon;
	    flags.panNgod = flags.pantheon;
	    flags.panCgod = flags.pantheon;
	    flags.panVgod = flags.pantheon;
		if(Role_if(PM_EXILE)){
			do{
				do flags.panLgod = randrole(AM_LAWFUL); while (!roles[flags.panLgod].lgod || philosophy_index(roles[flags.panLgod].lgod));
				do flags.panNgod = randrole(AM_NEUTRAL); while (!roles[flags.panNgod].ngod || philosophy_index(roles[flags.panNgod].ngod));
				do flags.panCgod = randrole(AM_CHAOTIC); while (!roles[flags.panCgod].cgod || philosophy_index(roles[flags.panCgod].cgod));
				do flags.panVgod = randrole(0); while (!roles[flags.panVgod].vgod || philosophy_index(roles[flags.panVgod].vgod));
			} while(flags.panLgod == flags.panNgod
					|| flags.panLgod == flags.panCgod
					|| flags.panNgod == flags.panCgod
					|| flags.panLgod == flags.panVgod 
					|| flags.panNgod == flags.panVgod 
					|| flags.panCgod == flags.panVgod 
					);
		}
	}
	if((Pantheon_if(PM_NOBLEMAN) || Role_if(PM_NOBLEMAN)) && Race_if(PM_VAMPIRE))
		urole.questarti = ART_VESTMENT_OF_HELL;
	
	if(Role_if(PM_EXILE)){
		urole.lgod = roles[flags.panLgod].lgod;
		urole.ngod = roles[flags.panNgod].ngod;
		urole.cgod = roles[flags.panCgod].cgod;
		urole.vgod = roles[flags.panVgod].vgod;
		if(roles[flags.panLgod].guardnum){
			mons[roles[flags.panLgod].guardnum].mflagst &= ~(MT_CLOSE|MT_PEACEFUL);
			mons[roles[flags.panLgod].guardnum].mflagst |= MT_HOSTILE;
			mons[roles[flags.panLgod].guardnum].msound = MS_CUSS;
		}
		if(roles[flags.panNgod].guardnum){
			mons[roles[flags.panNgod].guardnum].mflagst &= ~(MT_CLOSE|MT_PEACEFUL);
			mons[roles[flags.panNgod].guardnum].mflagst |= MT_HOSTILE;
			mons[roles[flags.panNgod].guardnum].msound = MS_CUSS;
		}
		if(roles[flags.panCgod].guardnum){
			mons[roles[flags.panCgod].guardnum].mflagst &= ~(MT_CLOSE|MT_PEACEFUL);
			mons[roles[flags.panCgod].guardnum].mflagst |= MT_HOSTILE;
			mons[roles[flags.panCgod].guardnum].msound = MS_CUSS;
		}
	} else if(Race_if(PM_DROW) && (Role_if(PM_PRIEST) || Role_if(PM_ROGUE) || Role_if(PM_RANGER) || Role_if(PM_WIZARD) || Role_if(PM_NOBLEMAN))){
		flags.racial_pantheon = PM_DROW;
		urole.rank[0] = DrowRanks[0];
		urole.rank[1] = DrowRanks[1];
		urole.rank[2] = DrowRanks[2];
		urole.rank[3] = DrowRanks[3];
		urole.rank[4] = DrowRanks[4];
		urole.rank[5] = DrowRanks[5];
		urole.rank[6] = DrowRanks[6];
		urole.rank[7] = DrowRanks[7];
		urole.rank[8] = DrowRanks[8];
		if(flags.initgend){
			/*true = female*/
			if(Role_if(PM_NOBLEMAN)){
				urole.filecode = "Ndr";
				
				urole.lgod = GOD_VER_TAS;
				urole.ngod = GOD_KIARANSALI;
				urole.cgod = GOD_LOLTH;
				urole.vgod = GOD_KIARANSALI;
				
				urole.homebase = "your house";
				urole.intermed = "DRA-MUR-SHOU";
				urole.questarti = ART_WEB_OF_THE_CHOSEN;
				
				urole.ldrnum = PM_MOTHER;
				urole.guardnum = PM_SISTER;
				urole.neminum = PM_ELDER_BRAIN;
				
				urole.enemy1num = PM_GRIMLOCK;
				urole.enemy2num = PM_UMBER_HULK;
				urole.enemy1sym = S_WORM;
				urole.enemy2sym = S_UMBER;
			} else {
				urole.filecode = "Dro";
				urole.lgod = GOD_EILISTRAEE;
				urole.ngod = GOD_KIARANSALI;
				urole.cgod = GOD_LOLTH;
				urole.vgod = GOD_KIARANSALI;
				if(Role_if(PM_PRIEST)){
					urole.spelspec = DrowPriestessFavoredSpell;
					urole.spelsbon = DrowPriestessFavoredBonus;
				}
				if(flags.stag == 0){
					
					urole.homebase = "Menzoberranzan";
					urole.intermed = "the drider caves";
					urole.questarti = ART_SILVER_STARLIGHT;
					
					urole.ldrnum = PM_ECLAVDRA;
					urole.guardnum = PM_DROW_MATRON_MOTHER;
					urole.neminum = PM_SEYLL_AUZKOVYN;
					
					urole.enemy1num = PM_GREY_ELF;
					urole.enemy2num = PM_ELF_LORD;
					urole.enemy1sym = S_QUADRUPED;
					urole.enemy2sym = S_LAW_ANGEL;
				} else {					
					urole.homebase = "the Grove of Eilistraee";
					urole.intermed = "Menzoberranzan";
					urole.questarti = ART_TENTACLE_ROD;
					
					urole.ldrnum = PM_SEYLL_AUZKOVYN;
					urole.guardnum = PM_STJARNA_ALFR;
					urole.neminum = PM_ECLAVDRA;
					
					urole.enemy1num = PM_HEDROW_WARRIOR;
					urole.enemy2num = PM_DROW_MATRON;
					urole.enemy1sym = S_SPIDER;
					urole.enemy2sym = S_DEMON;
				}
			}
		} else {
			if(Role_if(PM_NOBLEMAN)){
				urole.filecode = "Nhd";
				
				urole.lgod = GOD_VER_TAS;
				urole.ngod = GOD_KEPTOLO;
				urole.cgod = GOD_GHAUNADAUR;
				urole.vgod = GOD_KIARANSALI;
				
				urole.homebase = "your house";
				urole.intermed = "Eryndlyn";
				urole.questarti = ART_CLOAK_OF_THE_CONSORT;
				
				urole.ldrnum = PM_DROW_NOVICE;
				urole.guardnum = PM_HOUSELESS_DROW;
				urole.neminum = PM_A_SALOM;
				
				urole.enemy1num = PM_HEDROW_ZOMBIE;
				urole.enemy2num = PM_DROW_MUMMY;
				urole.enemy1sym = S_FUNGUS;
				urole.enemy2sym = S_DEMON;
			} else {
				urole.filecode = "Hdr";
				urole.lgod = GOD_EDDERGUD;
				urole.ngod = GOD_VHAERAUN;
				urole.cgod = GOD_LOLTH;
				urole.vgod = GOD_KIARANSALI;
				
				if(flags.stag == 0){
					urole.homebase = "Menzoberranzan";
					urole.intermed = "the drider caves";
					urole.questarti = ART_DARKWEAVER_S_CLOAK;
					
					urole.ldrnum = PM_ECLAVDRA;
					urole.guardnum = PM_DROW_MATRON_MOTHER;
					urole.neminum = PM_DARUTH_XAXOX;
					
					urole.enemy1num = PM_EDDERKOP;
					urole.enemy2num = PM_HEDROW_WIZARD;
					urole.enemy1sym = S_MUMMY;
					urole.enemy2sym = S_UMBER;
				} else {
					urole.homebase = "Tower Xaxox";
					urole.intermed = "Menzoberranzan";
					urole.questarti = ART_TENTACLE_ROD;
					
					urole.ldrnum = PM_DARUTH_XAXOX;
					urole.guardnum = PM_DROW_ALIENIST;
					urole.neminum = PM_ECLAVDRA;
					
					urole.enemy1num = PM_HEDROW_ZOMBIE;
					urole.enemy2num = PM_DROW_MATRON;
					urole.enemy1sym = S_DEMON;
					urole.enemy2sym = S_ZOMBIE;
				}
			}
		}
	} else if((RACE_IF_DROW) && Role_if(PM_HEALER)){
		urole.filecode = "Dhl";
		urole.lgod = GOD_ILMATER;
		urole.ngod = GOD_PEN_A;
		urole.cgod = GOD_GHAUNADAUR;
		urole.vgod = GOD_KIARANSALI;

		urole.homebase = "Ceiling District";/*Menzoberranzan*/
		urole.intermed = "Floor District";
		urole.questarti = ART_ESSCOOAHLIPBOOURRR; /*Steals items and stores them weightlessly, but can only be accessed via #invoke. Deals bonus damage with repeated hits.*/
		
		urole.ldrnum = PM_SHUUSHAR_THE_ENLIGHTENED;
		urole.guardnum = PM_ALLIANCE_VANGUARD; /*Also drow commoners*/
		urole.neminum = PM_BLIBDOOLPOOLP__GRAVEN_INTO_FLESH; /*Chuul/drow grab and steal magic items. Demogorgon cultists? Madness causes victims to imagine different natural attacks for themselves*/
		
		urole.enemy1num = PM_DUERGAR;
		urole.enemy2num = PM_KUO_TOA;
		urole.enemy1sym = S_HUMANOID;
		urole.enemy2sym = S_HUMANOID;
		for(int i = 0; i<6; i++){
			dungeons[quest_dnum].connect_side[i] = !rn2(3) ? CONNECT_LEFT : rn2(2) ? CONNECT_CENT : CONNECT_RGHT;
		}
	} else if((Race_if(PM_ELF) || Pantheon_if(PM_ELF)) && (Role_if(PM_RANGER) || Role_if(PM_WIZARD) || Role_if(PM_NOBLEMAN))){
		flags.racial_pantheon = PM_ELF;
		urole.filecode = "Elf";
		
		if(Role_if(PM_RANGER)){
			urole.spelspec = ElfRangerFavoredSpell;
			urole.spelsbon = ElfRangerFavoredBonus;
		}
		
		urole.rank[0] = ElfRangerRanks[0];
		urole.rank[1] = ElfRangerRanks[1];
		urole.rank[2] = ElfRangerRanks[2];
		urole.rank[3] = ElfRangerRanks[3];
		urole.rank[4] = ElfRangerRanks[4];
		urole.rank[5] = ElfRangerRanks[5];
		urole.rank[6] = ElfRangerRanks[6];
		urole.rank[7] = ElfRangerRanks[7];
		urole.rank[8] = ElfRangerRanks[8];
		
		if(Role_if(PM_RANGER)){
			urole.lgod = GOD_OROME;
			urole.ngod = GOD_YAVANNA;
			urole.cgod = GOD_TULKAS;
			urole.vgod = GOD_MELKOR_MORGOTH;
		} else {
			if(flags.initgend){ /*true = female*/
				urole.lgod = GOD_VARDA_ELENTARI;
				urole.ngod = GOD_MANDOS;
				urole.cgod = GOD_NESSA;
				urole.vgod = GOD_MELKOR_MORGOTH;
			} else {
				urole.lgod = GOD_MANWE_SULIMO;
				urole.ngod = GOD_YAVANNA;
				urole.cgod = GOD_LORIEN;
				urole.vgod = GOD_MELKOR_MORGOTH;
			}
		}
		
		urole.homebase = "Caras Galadhon";
		urole.intermed = "the Mirkwood caves";
		urole.questarti = ART_PALANTIR_OF_WESTERNESSE;
		
		urole.ldrnum = PM_GALADRIEL;
		urole.guardnum = PM_HIGH_ELF;
		urole.neminum = PM_NECROMANCER;
		
		urole.enemy1num = PM_MORDOR_ORC;
		urole.enemy2num = PM_ORC_SHAMAN;
		urole.enemy1sym = S_SPIDER;
		urole.enemy2sym = S_TROLL;
	}  else if(Race_if(PM_ELF) && Role_if(PM_PRIEST)){
		flags.racial_pantheon = PM_ELF;
		urole.filecode = "Elf";
		
		urole.homebase = "Caras Galadhon";
		urole.intermed = "the Mirkwood caves";
		urole.questarti = ART_PALANTIR_OF_WESTERNESSE;
		
		urole.ldrnum = PM_GALADRIEL;
		urole.guardnum = PM_HIGH_ELF;
		urole.neminum = PM_NECROMANCER;
		
		if(flags.initgend){ /*true = female*/
			urole.lgod = GOD_VARDA_ELENTARI;
			urole.ngod = GOD_MANDOS;
			urole.cgod = GOD_NESSA;
			urole.vgod = GOD_MELKOR_MORGOTH;
		} else {
			urole.lgod = GOD_MANWE_SULIMO;
			urole.ngod = GOD_YAVANNA;
			urole.cgod = GOD_LORIEN;
			urole.vgod = GOD_MELKOR_MORGOTH;
		}
		urole.enemy1num = PM_ELF;
		urole.enemy2num = PM_ORC_SHAMAN;
		urole.enemy1sym = S_SPIDER;
		urole.enemy2sym = S_TROLL;
	} else if((Race_if(PM_DWARF) || Pantheon_if(PM_DWARF)) && (Role_if(PM_NOBLEMAN) || Role_if(PM_KNIGHT))){
		flags.racial_pantheon = PM_DWARF;
		// if(flags.questvar == 0){
			// // pline("picking dwarf quest");
			// flags.questvar = rnd(2);
		// }
		// if(flags.questvar == 1){
		if(Role_if(PM_KNIGHT)){
			urole.filecode = "Dna";
			
			urole.homebase = "Lake Town";
			urole.intermed = "Erebor";
			urole.questarti = ART_ARMOR_OF_EREBOR;
			
			urole.ldrnum = PM_THORIN_II_OAKENSHIELD;
			urole.guardnum = PM_DWARF_WARRIOR;
			urole.neminum = PM_BOLG;
			
			urole.petnum = NON_PM;
		} else {
			urole.filecode = "Dnb";
			
			urole.homebase = "Erebor";
			urole.intermed = "Khazad-dum";
			urole.questarti = ART_WAR_MASK_OF_DURIN;
			
			urole.ldrnum = PM_DAIN_II_IRONFOOT;
			urole.guardnum = PM_DWARF_WARRIOR;
			urole.neminum = PM_DURIN_S_BANE;
			
			urole.petnum = NON_PM;
		}
		urole.rank[0] = DwarfRanks[0];
		urole.rank[1] = DwarfRanks[1];
		urole.rank[2] = DwarfRanks[2];
		urole.rank[3] = DwarfRanks[3];
		urole.rank[4] = DwarfRanks[4];
		urole.rank[5] = DwarfRanks[5];
		urole.rank[6] = DwarfRanks[6];
		urole.rank[7] = DwarfRanks[7];
		urole.rank[8] = DwarfRanks[8];
		
		urole.lgod = GOD_MAHAL;
		urole.ngod = GOD_HOLASHNER;
		urole.cgod = GOD_ARMOK;
		urole.cgod = GOD_ABBATHOR;
		
		urole.enemy1num = PM_HILL_ORC;
		urole.enemy2num = PM_ORC_SHAMAN;
		urole.enemy1sym = S_TROLL;
		urole.enemy2sym = S_ORC;
	} else if ((Race_if(PM_GNOME) || Pantheon_if(PM_GNOME)) && (Role_if(PM_RANGER)) ) {
		flags.racial_pantheon = PM_GNOME;
		urole.filecode = "Gnr";
		
		urole.homebase = "the Golden Halls";
		urole.intermed = "Temple of Kurtulmak";
		urole.questarti = ART_ROGUE_GEAR_SPIRITS;
		
		urole.ldrnum = PM_DAMAGED_ARCADIAN_AVENGER;
		urole.guardnum = PM_GNOME_COMRADE;
		urole.neminum = PM_GREAT_HIGH_SHAMAN_OF_KURTULMAK;
		
		urole.lgod = GOD_KURTULMAK;
		urole.ngod = GOD_GARL_GLITTERGOLD;
		urole.cgod = GOD_URDLEN;
		urole.vgod = GOD_URDLEN;
		
		urole.enemy1num = PM_KOBOLD;
		urole.enemy2num = PM_LARGE_KOBOLD;
		urole.enemy1sym = S_IMP;
		urole.enemy2sym = S_KOBOLD;
	// } else if ((Race_if(PM_ORC) || Pantheon_if(PM_ORC)) && (Role_if(PM_RANGER)) ) {
		// flags.racial_pantheon = PM_ORC;
		// urole.filecode = "Ror";
		
		// urole.homebase = "";
		// urole.intermed = "";
		// urole.questarti = 0;/*Determined by first loot you obtain*/
		
		// urole.ldrnum = PM_ORC_WARCHIEF;
		// urole.guardnum = PM_ORC_WARRIOR;
		// urole.neminum = 0;/*Determined by first loot you obtain*/
		
		// urole.lgod = OrcLgod;
		// urole.ngod = OrcNgod;
		// urole.cgod = OrcCgod;
		
		// urole.enemy1num = PM_WOLF;
		// urole.enemy2num = PM_MASTODON;
		// urole.enemy1sym = S_QUADRUPED;
		// urole.enemy2sym = S_LAW_ANGEL;
	} else if (Race_if(PM_HALF_DRAGON) && Role_if(PM_NOBLEMAN) && flags.initgend) {
		if(flags.initgend){
			flags.racial_pantheon = PM_HALF_DRAGON;
			urole.filecode = "Hdf";
			urole.petnum = PM_UNDEAD_KNIGHT;
			
			urole.homebase = "the forlorn settlement";
			urole.intermed = "the Cathedral of Velka";
			urole.questarti = ART_FRIEDE_S_SCYTHE;
			
			urole.ldrnum = NON_PM;//PM_CROW_WINGED_HALF_DRAGON;
			urole.guardnum = PM_CORVIAN;
			urole.neminum = PM_BASTARD_OF_THE_BOREAL_VALLEY;
			
			urole.lgod = GOD_GWYN__LORD_OF_SUNLIGHT;
			urole.ngod = GOD_GWYNEVERE__PRINCESS_OF_SUN;
			urole.cgod = GOD_DARK_SUN_GWYNDOLIN;
			urole.vgod = GOD_MANUS__FATHER_OF_THE_ABYSS;
			
			urole.rank[0] = FemHDNobRanks[0];
			urole.rank[1] = FemHDNobRanks[1];
			urole.rank[2] = FemHDNobRanks[2];
			urole.rank[3] = FemHDNobRanks[3];
			urole.rank[4] = FemHDNobRanks[4];
			urole.rank[5] = FemHDNobRanks[5];
			urole.rank[6] = FemHDNobRanks[6];
			urole.rank[7] = FemHDNobRanks[7];
			urole.rank[8] = FemHDNobRanks[8];
			
			urole.enemy1num = PM_ZOMBIE;
			urole.enemy2num = PM_CORVIAN_KNIGHT;
			urole.enemy1sym = S_ZOMBIE;
			urole.enemy2sym = S_GOLEM;
			
			urace.attrmax[A_STR] = STR19(20);
			urace.attrmax[A_DEX] = 20;
			urace.attrmax[A_CON] = 18;
			quest_status.leader_is_dead = TRUE;
		} else {
			flags.racial_pantheon = PM_HALF_DRAGON;
			urole.filecode = "Hdm";
			urole.petnum = PM_UNDEAD_KNIGHT;
			
			urole.homebase = "the lost towertop";
			urole.intermed = "the Archdragon Caves";
			urole.questarti = ART_DRAGON_S_HEART_STONE;
			
			urole.ldrnum = PM_ADVENTURESS_ZARIA;
			urole.guardnum = NON_PM;
			urole.neminum = PM_VECHERNYAYA_THE_SUN_S_GRAVE_KEEPER;
			
			urole.lgod = GOD_GWYN__LORD_OF_SUNLIGHT;
			urole.ngod = GOD_GWYNEVERE__PRINCESS_OF_SUN;
			urole.cgod = GOD_DARK_SUN_GWYNDOLIN;
			
			urole.enemy1num = PM_MAN_SERPENT_SOLDIER;
			urole.enemy2num = PM_MAN_SERPENT_MAGE;
			urole.enemy1sym = S_SNAKE;
			urole.enemy2sym = S_LIZARD;
			
			urace.attrmax[A_STR] = STR19(20);
			urace.attrmax[A_DEX] = 18;
			urace.attrmax[A_CON] = 20;
		}
	} else if (!urole.lgod) {
	    urole.lgod = roles[flags.pantheon].lgod;
	    urole.ngod = roles[flags.pantheon].ngod;
	    urole.cgod = roles[flags.pantheon].cgod;
	}
	if(flags.leader_backstab){
		mons[urole.ldrnum].msound = MS_CUSS;
		mons[urole.ldrnum].mflagst &= ~(MT_PEACEFUL);
		mons[urole.ldrnum].mflagst |= (MT_WANTSARTI|MT_WAITFORU|MT_STALK|MT_HOSTILE);
		mons[urole.ldrnum].mflagsg |= MG_NASTY;
		
		mons[urole.guardnum].msound = MS_CUSS;
		mons[urole.guardnum].mflagst &= ~(MT_PEACEFUL);
		mons[urole.guardnum].mflagst |= (MT_WAITFORU|MT_STALK|MT_HOSTILE);
		mons[urole.guardnum].mflagsg |= MG_NASTY;
	} else {
		/* Fix up the quest leader */
		if (urole.ldrnum != NON_PM) {
			mons[urole.ldrnum].msound = MS_LEADER;
			mons[urole.ldrnum].mflagst |= (MT_PEACEFUL|MT_CLOSE);
			mons[urole.ldrnum].mflagst &= ~(MT_WAITFORU|MT_COVETOUS);
		}

		/* Fix up the quest guardians */
		if (urole.guardnum != NON_PM) {
			mons[urole.guardnum].mflagst |= (MT_PEACEFUL);
			mons[urole.guardnum].mflagst &= ~(MT_WAITFORU|MT_COVETOUS);
		}
		if(Race_if(PM_DROW) && (Role_if(PM_PRIEST) || Role_if(PM_ROGUE) || Role_if(PM_RANGER) || Role_if(PM_WIZARD))){
			mons[PM_HEDROW_MASTER_WIZARD].msound = MS_GUARDIAN; /*:( :(*/
		}
	}
	/* Fix up the quest nemesis */
	if (urole.neminum != NON_PM
		 && !(Race_if(PM_DWARF) && (Role_if(PM_KNIGHT) || Role_if(PM_NOBLEMAN)))
		 && !(Race_if(PM_DROW) && Role_if(PM_NOBLEMAN) && flags.initgend)
		 && !(urole.neminum == PM_BLIBDOOLPOOLP__GRAVEN_INTO_FLESH)
	) {
	    mons[urole.neminum].msound = MS_NEMESIS;
	    mons[urole.neminum].mflagst &= ~(MT_PEACEFUL);
	    mons[urole.neminum].mflagst |= (MT_WANTSARTI|MT_WAITFORU|MT_STALK|MT_HOSTILE);
	    mons[urole.neminum].mflagsg |= MG_NASTY;
	}
	
	if(Role_if(PM_ANACHRONONAUT)){
		//Drow noble nemesis is regular monster for anachrononauts
		mons[PM_ELDER_BRAIN].msound = MS_SILENT;
		mons[PM_ELDER_BRAIN].geno &= ~G_UNIQ;
		urole.lgod = GOD_ILSENSINE;
	}

	if(!Role_if(PM_CAVEMAN)){
		//Caveman nemesis is regular unique for others
		mons[PM_CHROMATIC_DRAGON].msound = MS_ROAR;
		mons[PM_CHROMATIC_DRAGON].mflagst &= ~MT_WANTSARTI;
	}

	// /* Fix up infravision */
	// if (mons[urace.malenum].mflagsv & MV_INFRAVISION) {
	    // /* although an infravision intrinsic is possible, infravision
	     // * is purely a property of the physical race.  This means that we
	     // * must put the infravision flag in the player's current race
	     // * (either that or have separate permonst entries for
	     // * elven/non-elven members of each class).  The side effect is that
	     // * all NPCs of that class will have (probably bogus) infravision,
	     // * but since infravision has no effect for NPCs anyway we can
	     // * ignore this.
	     // */
	    // mons[urole.malenum].mflagsv |= MV_INFRAVISION;
	    // if (urole.femalenum != NON_PM)
	    	// mons[urole.femalenum].mflagsv |= MV_INFRAVISION;
	// }
	
	/* Fix up the unknown firearms descriptions */
	if(Role_if(PM_PIRATE) || Role_if(PM_ANACHRONONAUT) || Role_if(PM_UNDEAD_HUNTER)){
		COPY_OBJ_DESCR(objects[FLINTLOCK], objects[HANDGUN]);
		COPY_OBJ_DESCR(objects[DUCK_S_FOOT_PISTOL], objects[HANDGUN]);
		COPY_OBJ_DESCR(objects[EVELYN], objects[HANDGUN]);
		COPY_OBJ_DESCR(objects[PISTOL], objects[HANDGUN]);
		
		COPY_OBJ_DESCR(objects[RIFLE], objects[LONG_GUN]);
		COPY_OBJ_DESCR(objects[ASSAULT_RIFLE], objects[LONG_GUN]);
		COPY_OBJ_DESCR(objects[SNIPER_RIFLE], objects[LONG_GUN]);
		COPY_OBJ_DESCR(objects[SHOTGUN], objects[LONG_GUN]);
		COPY_OBJ_DESCR(objects[AUTO_SHOTGUN], objects[LONG_GUN]);
		
		COPY_OBJ_DESCR(objects[SUBMACHINE_GUN], objects[GUN]);
		
		COPY_OBJ_DESCR(objects[HEAVY_MACHINE_GUN], objects[HEAVY_GUN]);
		COPY_OBJ_DESCR(objects[GRENADE_LAUNCHER], objects[HEAVY_GUN]);
	}
	/* Adjust lovemask and hatemask */
	if(Role_if(PM_CONVICT) || Role_if(PM_MADMAN)){
        urace.hatemask |= urace.lovemask;   /* Hated by the race's allies */
        urace.lovemask = 0; /* Pariahs of their race */
	}
	else if(Role_if(PM_HEALER) && (RACE_IF_DROW)){
		urace.lovemask |= MA_FEY|MA_ELF;
		urace.hatemask = MA_ORC;
	}
	else if(Role_if(PM_KENSEI)){
		urace.hatemask |= (MA_FEY|MA_DEMON|MA_UNDEAD);
		urace.lovemask &=~(MA_FEY|MA_DEMON|MA_UNDEAD);
	}

	/* Artifacts are fixed in hack_artifacts() */

	/* Success! */
	return;
}

void
role_edit()
{
	/* Kensei quest enemy adjustments */
	if(Role_if(PM_KENSEI)){
		if(Race_if(PM_GITHZERAI) || Race_if(PM_GITHYANKI)){
			urole.enemy2num = PM_MIND_FLAYER;
		}
		else if(u.role_variant == ART_MALICE){
			urole.enemy2num = PM_HUNGRY_DEAD;
		}
		else if(u.role_variant == ART_BOREAL_SCEPTER){
			urole.enemy2num = PM_HUNGRY_DEAD;
		}
		else if(u.role_variant == ART_ANSERMEE){
			urole.enemy2num = PM_VEGEPYGMY_SHAMAN;
		}
		else if(u.role_variant == ART_KIKU_ICHIMONJI){
			urole.enemy2num = PM_SAMURAI;
		}
		else if(u.role_variant == ART_GREEN_DESTINY){
			urole.enemy2num = PM_NINJA;
		}
		else if(u.role_variant == ART_RINGIL){
			urole.enemy1sym = S_WRAITH;
		}
		else if(u.role_variant == ART_WHIRLING_SWORD){
			urole.enemy2num = PM_LILITU;
		}
		else if(u.role_variant == ART_SUN_S_BOW){
			urole.enemy1sym = S_NAGA;
		}
		else if(u.role_variant == ART_ANCIENT_RITUAL_SWORD){
			urole.enemy2num = PM_ERINYS;
		}
		else if(Race_if(PM_INCANTIFIER)){
			urole.enemy2num = PM_MIRKWOOD_SPIDER;
			urole.enemy2sym = S_SPIDER;
		}
	}
}

int
get_vgod(int pantheon)
{
	return roles[pantheon].vgod;
}

const char *
Hello(mtmp)
struct monst *mtmp;
{
	switch (Role_switch) {
	case PM_KNIGHT:
	    return ("Salutations"); /* Olde English */
	case PM_KENSEI:
	case PM_SAMURAI:
	    return (mtmp && mtmp->mtyp == PM_SHOPKEEPER ?
	    		"Irasshaimase" : "Konnichi wa"); /* Japanese */
	case PM_PIRATE:
		return ("Ahoy");
#ifdef TOURIST
	case PM_TOURIST:
	    return ("Aloha");       /* Hawaiian */
#endif
	case PM_VALKYRIE:
	    return (
#ifdef MAIL
	    		mtmp && mtmp->mtyp == PM_MAIL_DAEMON ? "Hallo" :
#endif
	    		"Velkommen");   /* Norse */
	default:
	    return ("Hello");
	}
}

const char *
Goodbye()
{
	switch (Role_switch) {
	case PM_KNIGHT:
	    return ("Fare thee well");  /* Olde English */
	case PM_KENSEI:
	case PM_SAMURAI:
	    return ("Sayonara");        /* Japanese */
#ifdef TOURIST
	case PM_TOURIST:
	    return ("Aloha");           /* Hawaiian */
#endif
	case PM_VALKYRIE:
	    return ("Farvel");          /* Norse */
	default:
	    return ("Goodbye");
	}
}

#ifdef RECORD_ACHIEVE
void
add_imp_record(prop)
long prop;
{
	int i, count = 0;
	achieve.iea_flags |= prop;
	for(i=0; i<64; i++){
		if(achieve.iea_flags & (0x1L<<i)){
			count++;
		}
	}
	if(count >= 15){
		set_trophy(IEA_UPGRADES);
	}
}

void
give_quest_trophy()
{
	if(urole.neminum == PM_MINION_OF_TEZCATLIPOCA)
		set_trophy(ARC_QUEST);
	else if(urole.neminum == PM_CHROMATIC_DRAGON)
		set_trophy(CAV_QUEST);
	else if(urole.neminum == PM_WARDEN_ARIANNA)
		set_trophy(CON_QUEST);
	else if(urole.neminum == PM_NECROMANCER)
		set_trophy(ELF_SHR_QUEST);
	else if(flags.initgend && (urole.neminum == PM_SEYLL_AUZKOVYN || urole.neminum == PM_ECLAVDRA))
		set_trophy(DRO_SHR_QUEST);
	else if(!flags.initgend && (urole.neminum == PM_DARUTH_XAXOX || urole.neminum == PM_ECLAVDRA))
		set_trophy(HDR_SHR_QUEST);
	else if(urole.neminum == PM_NIMUNE)
		set_trophy(KNI_QUEST);
	else if(Role_if(PM_ANACHRONONAUT)){
		if(Race_if(PM_ANDROID))
			set_trophy(AND_QUEST);
		else
			set_trophy(ANA_QUEST);
	}
	else if(urole.neminum == PM_ACERERAK)
		set_trophy(BIN_QUEST);
	else if(urole.neminum == PM_REBEL_RINGLEADER)
		set_trophy(NOB_QUEST);
	else if(urole.neminum == PM_DURIN_S_BANE)
		set_trophy(DWA_NOB_QUEST);
	else if(urole.neminum == PM_BOLG)
		set_trophy(DWA_KNI_QUEST);
	else if(urole.neminum == PM_ELDER_BRAIN)
		set_trophy(DRO_NOB_QUEST);
	else if(urole.neminum == PM_A_SALOM)
		set_trophy(HDR_NOB_QUEST);
	else if(urole.neminum == PM_BASTARD_OF_THE_BOREAL_VALLEY)
		set_trophy(FEM_DRA_NOB_QUEST);
	else if(urole.neminum == PM_BLACKBEARD_S_GHOST)
		set_trophy(PIR_QUEST);
	else if(urole.neminum == PM_AGLAOPE)
		set_trophy(BRD_QUEST);
	else if(urole.neminum == PM_GREAT_HIGH_SHAMAN_OF_KURTULMAK)
		set_trophy(GNO_RAN_QUEST);
	else if(urole.neminum == PM_DOCTOR_ARCHER)
		set_trophy(MAD_QUEST);
	else if(urole.neminum == PM_MASTER_KAEN)
		set_trophy(MONK_QUEST);
	else if(urole.neminum == PM_BLUE_EYED_FOX)
		set_trophy(KEN_QUEST);
	else if(urole.neminum == PM_INDEX_WOLF)
		set_trophy(UH_QUEST);
	else if(urole.neminum == PM_CYCLOPS)
		set_trophy(HEA_QUEST);
	else if(urole.neminum == PM_BLIBDOOLPOOLP__GRAVEN_INTO_FLESH)
		set_trophy(DRO_HEA_QUEST);
	
	if(quest_status.second_thoughts)
		set_trophy(SECOND_THOUGHTS);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_ascension_trophy()
{
	if(Role_if(PM_ANACHRONONAUT) && flags.questprogress == 2)
		set_trophy(ANA_ASC);
	else if(Role_if(PM_EXILE))
		set_trophy(BIN_ASC);
	else if(Role_if(PM_UNDEAD_HUNTER) && quest_status.moon_close && philosophy_index(u.ualign.god))
		set_trophy(UH_ASC);
		
	if(Race_if(PM_CLOCKWORK_AUTOMATON))
		set_trophy(CLOCK_ASC);
	else if(Race_if(PM_CHIROPTERAN))
		set_trophy(CHIRO_ASC);
	else if(Race_if(PM_HALF_DRAGON))
		set_trophy(HALF_ASC);
	else if(Race_if(PM_YUKI_ONNA))
		set_trophy(YUKI_ASC);
	else if(Race_if(PM_CENTAUR) || Race_if(PM_FORMIAN) || Race_if(PM_DRIDER))
		set_trophy(CEN_ASC);
	else if(RACE_IF_TIEFLING)
		set_trophy(TIE_ASC);
	else if(RACE_IF_AASIMAR)
		set_trophy(AAS_ASC);
	else if(Race_if(PM_SILVERMAN))
		set_trophy(SIL_ASC);
	else if(Race_if(PM_SILVERKNIGHT))
		set_trophy(SKN_ASC);

	int i;
	int keys = 0;
	for(i = 0; i<9; i++){
		if(achieve.get_keys&(0x1 << i))
			keys++;
	}
	if(keys <= 2)
		set_trophy(SPEED_PHASE);
	
	//There were some bugs with these, which *should* be fixed, but check all of them anyway.
	check_mithardir_trophy();
	check_illumian_trophy();
	check_loadout_trophy();
	check_madman_trophy();
	check_drunkard_trophy();
}
#endif

#ifdef RECORD_ACHIEVE
void
give_lamashtu_trophy()
{
	set_trophy(LAMASHTU_KILL);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_baalphegor_trophy()
{
	set_trophy(BAALPHEGOR_KILL);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_angel_vault_trophy()
{
	set_trophy(ANGEL_VAULT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_ancient_vault_trophy()
{
	set_trophy(ANCIENT_VAULT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_tannin_vault_trophy()
{
	set_trophy(TANNINIM_VAULT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_devil_vault_trophy()
{
	set_trophy(DEVIL_VAULT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_demon_vault_trophy()
{
	set_trophy(DEMON_VAULT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_hell_vault_trophy(hv_id)
int hv_id;
{
	switch(hv_id){
		case VN_AKKABISH:
		case VN_SHALOSH:
		case VN_NACHASH:
		case VN_KHAAMNUN:
		case VN_RAGLAYIM:
		case VN_TERAPHIM:
		case VN_SARTAN:
			give_tannin_vault_trophy();
		break;
		case VN_A_O_BLESSINGS:
		case VN_A_O_VITALITY:
		case VN_A_O_CORRUPTION:
		case VN_A_O_BURNING_WASTES:
		case VN_A_O_THOUGHT:
		case VN_A_O_DEATH:
			give_ancient_vault_trophy();
		break;
		case VN_APOCALYPSE:
		case VN_HARROWER:
		case VN_MAD_ANGEL:
		case VN_JRT:
			give_angel_vault_trophy();
		case VN_N_PIT_FIEND:
			give_devil_vault_trophy();
		case VN_SHAYATEEN:
			give_demon_vault_trophy();
		break;
	}
}
#endif

#ifdef RECORD_ACHIEVE
void
give_castle_trophy()
{
	set_trophy(CASTLE_WISH);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_ugwish_trophy()
{
	set_trophy(UNKNOWN_WISH);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_law_trophy()
{
	set_trophy(LAW_QUEST);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_neutral_trophy()
{
	set_trophy(NEU_QUEST);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_chaos_temple_trophy()
{
	if(chaos_dvariant == TEMPLE_OF_CHAOS)
		set_trophy(CHA_QUEST);
}
#endif

#ifdef RECORD_ACHIEVE
void
check_mithardir_trophy()
{
	if(chaos_dvariant == MITHARDIR){
		if(u.ufirst_light && u.ufirst_sky && u.ufirst_life)
			set_trophy(MITH_QUEST);
	}
}
#endif

#ifdef RECORD_ACHIEVE
void
give_mordor_trophy()
{
	if(chaos_dvariant == MORDOR)
		set_trophy(MORD_QUEST);
}
#endif

#ifdef RECORD_ACHIEVE
void
check_illumian_trophy()
{
	int syls;
	syls = u.uaesh + u.ukrau + u.uhoon + u.uuur + u.unaen + u.uvaul;
	if(u.ufirst_light && u.ufirst_sky && u.ufirst_life && u.ufirst_know && syls >= 30 && u.sealsUsed&SEAL_TENEBROUS)
		set_trophy(ILLUMIAN);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_rescue_trophy()
{
	set_trophy(RESCUE);
}
#endif

#ifdef RECORD_ACHIEVE
void
check_loadout_trophy()
{
	long allupgrades = (OIL_STOVE|WOOD_STOVE|FAST_SWITCH|EFFICIENT_SWITCH|ARMOR_PLATING|PHASE_ENGINE|MAGIC_FURNACE|HELLFIRE_FURNACE|SCRAP_MAW);
	if((u.clockworkUpgrades&allupgrades) == allupgrades)
		set_trophy(FULL_LOADOUT);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_nightmare_hunter_trophy()
{
	set_trophy(NIGHTMAREHUNTER);
}
#endif

#ifdef RECORD_ACHIEVE
void
check_madman_trophy()
{
	int i;
	int count = 0;
	for(i = 0; i<64; i++){
		if(((u.umadness>>i) & 1) == 1)
			count++;
	}
	if(count >= 6)
		set_trophy(QUITE_MAD);
}
#endif

#ifdef RECORD_ACHIEVE
void
check_drunkard_trophy()
{
	if(u.udrunken >= 90)
		set_trophy(TOTAL_DRUNK);
}
#endif

#ifdef RECORD_ACHIEVE
void
give_bokrug_trophy()
{
	set_trophy(BOKRUG_QUEST);
}
#endif

/* role.c */
