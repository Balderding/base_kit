/* settings_table.h: every setting of the kit in one table (settings_table.c), the single place a setting is described:
   its name, type, default, environment override, the version it came in, whether it changes how a base looks, whether
   --all-new-off turns it off, and its row in docs\GUIDE.md section 6.
     bbb_kit.exe --tool settings           writes the GUIDE's settings table from this table (between its markers)
     bbb_kit.exe --tool settings --check   compares this table with settings.json, the built-in copy in runner.c
                                           (DEFAULT_SETTINGS) and the defaults and env names in the C sources;
                                           exit 1 on any mismatch (each printed), 0 when they all agree
     --all-new-off (for --job build and --tool prove)   sets KIT_<NAME>=0 for every row with new_feature 1, exactly as
                                           if each had been set by hand */
#ifndef SETTINGS_TABLE_H
#define SETTINGS_TABLE_H

typedef struct {
    const char *name;
    char type;                /* 'b' true/false, 'n' a number, 's' text, 'o' an object */
    const char *def;          /* the default a user gets (JSON text as in settings.json); NULL = none fixed */
    const char *env;          /* the environment variable that overrides it, NULL = none */
    const char *since;        /* the version it came in ("<=1.4": already in 1.4, where the history starts; "next": not released yet) */
    int look_changer;         /* 1: it changes how a base looks */
    int new_feature;          /* 1: a newer look that --all-new-off turns off */
    int read;                 /* 1: the C code reads it */
    const char *json;         /* its value in settings.json, NULL = not there */
    const char *builtin;      /* its value in the built-in copy (runner.c DEFAULT_SETTINGS), NULL = not there */
    const char *code;         /* the fallback written in the code where it is read (a C literal, or the expression), NULL = read without one */
    const char *shown;        /* the GUIDE's Default cell when it is not made from def, NULL = made from def */
    const char *guide;        /* the GUIDE's "What it does" text, NULL = not in the GUIDE */
    const char *note;         /* where the sources disagree, and other remarks */
} KitSetting;

extern const KitSetting KIT_SETTINGS[];
extern const int KIT_NSETTINGS;

/* --all-new-off: KIT_<NAME>=0 (the row's env) for every row with new_feature 1, in this process's environment (the
   helpers it starts inherit it). Returns how many were set. */
int settings_all_new_off(void);
/* the names set by settings_all_new_off, as "KIT_A=0 KIT_B=0 ..." */
const char *settings_all_new_off_text(char *buf, int cap);
/* bbb_kit.exe --tool settings [--check]; kit = the kit folder */
int settings_tool(int argc, char **argv, const char *kit);

#endif
