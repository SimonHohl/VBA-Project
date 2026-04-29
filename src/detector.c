#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "detector.h"

static const rule_t rules[] = {
    /* Classic tautology attacks */
    {"' OR 1=1",           "Tautology: OR 1=1",                   THREAT_DANGEROUS},
    {"' OR '1'='1",        "Tautology: OR '1'='1",               THREAT_DANGEROUS},
    {"' OR 'a'='a",        "Tautology: OR 'a'='a",               THREAT_DANGEROUS},
    {"' OR TRUE",          "Tautology: OR TRUE",                  THREAT_DANGEROUS},
    {"') OR ('1'='1",      "Tautology: slevy s zavorkami",       THREAT_DANGEROUS},

    /* Comment-based injection */
    {"' --",               "Komentarovy utok: --",                THREAT_DANGEROUS},
    {"' #",                "Komentarovy utok: #",                 THREAT_DANGEROUS},
    {"'/*",                "Komentarovy utok: /*",                THREAT_DANGEROUS},

    /* Union-based */
    {" UNION SELECT",      "Union-based injection",               THREAT_DANGEROUS},
    {" UNION ALL SELECT",  "Union-based injection (ALL)",          THREAT_DANGEROUS},

    /* Stacked queries */
    {"; DROP ",            "Drop table pokus",                    THREAT_DANGEROUS},
    {"; DELETE ",          "Delete pokus",                        THREAT_DANGEROUS},
    {"; INSERT ",          "Insert pokus",                        THREAT_WARNING},
    {"; UPDATE ",          "Update pokus",                        THREAT_WARNING},

    /* Suspicious patterns */
    {"' OR ",              "Podezrely OR po uvozovce",            THREAT_WARNING},
    {"' AND ",             "Podezrely AND po uvozovce",           THREAT_WARNING},
    {"' ;",                "Strednik po uvozovce",                THREAT_WARNING},
    {"EXEC(",              "Podezrely EXEC volani",               THREAT_WARNING},
    {"EXECUTE(",           "Podezrely EXECUTE volani",            THREAT_WARNING},
};

static const int rule_count = sizeof(rules) / sizeof(rules[0]);

static void to_lower_str(const char *src, char *dst, size_t dst_size) {
    size_t i;
    for (i = 0; i < dst_size - 1 && src[i] != '\0'; i++) {
        dst[i] = (char)tolower((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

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
