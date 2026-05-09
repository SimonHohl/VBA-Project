#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "detector.h"

/* Rule list - pattern, description for the user, and threat level */
static const rule_t rules[] = {
    {"' OR 1=1",           "Tautologie: OR 1=1",                  THREAT_DANGEROUS},
    {"' OR '1'='1",        "Tautologie: OR '1'='1",               THREAT_DANGEROUS},
    {"' OR 'a'='a",        "Tautologie: OR 'a'='a",               THREAT_DANGEROUS},
    {"' OR TRUE",          "Tautologie: OR TRUE",                 THREAT_DANGEROUS},
    {"') OR ('1'='1",      "Tautologie se zavorkami",             THREAT_DANGEROUS},

    {"' --",               "Komentarovy utok: --",                THREAT_DANGEROUS},
    {"' #",                "Komentarovy utok: #",                 THREAT_DANGEROUS},
    {"'/*",                "Komentarovy utok: /*",                THREAT_DANGEROUS},

    {" UNION SELECT",      "UNION-based injekce",                 THREAT_DANGEROUS},
    {" UNION ALL SELECT",  "UNION ALL injekce",                   THREAT_DANGEROUS},

    {"; DROP ",            "Pokus o smazani tabulky",             THREAT_DANGEROUS},
    {"; DELETE ",          "Pokus o smazani radku",               THREAT_DANGEROUS},
    {"; INSERT ",          "Skryty INSERT za strednikem",         THREAT_WARNING},
    {"; UPDATE ",          "Skryty UPDATE za strednikem",         THREAT_WARNING},

    {"' OR ",              "Podezrele OR za uvozovkou",           THREAT_WARNING},
    {"' AND ",             "Podezrele AND za uvozovkou",          THREAT_WARNING},
    {"' ;",                "Strednik za uvozovkou",               THREAT_WARNING},
    {"EXEC(",              "Volani EXEC",                         THREAT_WARNING},
    {"EXECUTE(",           "Volani EXECUTE",                      THREAT_WARNING},
};

static const int rule_count = sizeof(rules) / sizeof(rules[0]);

/* Lowercases a string so matching is case-insensitive */
static void to_lower_str(const char *src, char *dst, size_t dst_size) {
    size_t i;
    for (i = 0; i < dst_size - 1 && src[i] != '\0'; i++) {
        dst[i] = (char)tolower((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

/* Runs all rules over the input and returns the highest threat level found */
int detector_analyze(const char *query) {
    char lower_query[2048];
    threat_level_t max_threat = THREAT_SAFE;

    to_lower_str(query, lower_query, sizeof(lower_query));

    for (int i = 0; i < rule_count; i++) {
        char lower_pattern[256];
        to_lower_str(rules[i].pattern, lower_pattern, sizeof(lower_pattern));

        if (strstr(lower_query, lower_pattern) != NULL) {
            printf("  [!] Pravidlo: %s (%s)\n", rules[i].description, rules[i].pattern);
            if (rules[i].level > max_threat) {
                max_threat = rules[i].level;
            }
        }
    }

    return max_threat;
}
