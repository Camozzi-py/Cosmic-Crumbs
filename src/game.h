#ifndef COSMIC_GAME_H
#define COSMIC_GAME_H
#define PRODUCERS 5
#define SAVE_CAPACITY 2048
#define COOKIE_LIMIT 1e250
typedef struct {
    double cookies, baked, clicks, at;
    int owned[PRODUCERS], upgrades[PRODUCERS], sound;
} Game;
typedef enum {
    RARITY_NONE = 0,
    RARITY_COMMON = 1,
    RARITY_UNCOMMON = 2,
    RARITY_RARE = 3,
    RARITY_EPIC = 4,
    RARITY_LEGENDARY = 5,
    RARITY_SUPREME = 6
} UpgradeRarity;
typedef enum {
    UPGRADE_NONE = 0,
    UPGRADE_STANDARD = 1,
    UPGRADE_UNIQUE = 2,
    UPGRADE_SYNERGY = 3
} UpgradeType;
typedef struct {
    const char *name;
    const char *description;
    UpgradeRarity rarity;
    UpgradeType type;
    double base_cost;
    double multiplier;
    int max_level;
} Upgrade;
typedef struct { const char *name, *upgrade; int cost, rate; } Producer;
typedef struct { int count; double cost; } Offer;
extern const Producer shop[PRODUCERS];
int threshold(int tier);
double boost(int tier);
double production(const Game *g);
double settle(Game *g, double now);
void bake(Game *g);
Offer quote(const Game *g, int slot, int quantity); /* zero quantity buys max */
double payback_seconds(const Game *g, int slot, Offer offer);
double upgrade_cost(const Game *g, int slot);
int purchase(Game *g, int slot, int quantity, int upgrade);
int milestone(double total, char *name, double *goal);
void format_amount(char *out, double n);
int decode_save(const char *json, double now, Game *out);
int encode_save(const Game *g, char out[SAVE_CAPACITY]);
#endif
