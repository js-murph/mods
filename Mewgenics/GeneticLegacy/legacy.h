enum { STR, DEX, CON, INT, SPD, CHA, LCK, STATS };
typedef struct { int base[STATS], permanent[STATS], injury[STATS]; } Stats;
extern unsigned char *session;
int ceiling(void);
double inheritance(const Stats *a, const Stats *b, int i, int value, int cap);
