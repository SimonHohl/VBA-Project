#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "detector.h"
#include "database.h"
#include "input.h"

#define MAX_INPUT_LEN 1024

/* Main loop - reads queries, asks the detector, and runs safe ones against the DB */
int main(void) {
    char input[MAX_INPUT_LEN];
    char sanitized[MAX_INPUT_LEN];
    db_init();

    printf("=== SQL Injection Detector ===\n\n");
    printf("Aktualni tabulka 'users':\n");
    db_print_table();
    printf("\n");
    fflush(stdout);

    while (1) {
        printf("Zadejte SQL dotaz (nebo 'quit' pro ukonceni):\n");
        printf("> ");

        if (input_read_line(input, sizeof(input)) == NULL) {
            break;
        }

        if (strcmp(input, "quit") == 0) {
            break;
        }

        if (strlen(input) == 0) {
            continue;
        }

        printf("\n--- Analyza vstupu ---\n");
        printf("Puvodni dotaz: %s\n", input);

        int threat_level = detector_analyze(input);

        input_sanitize(input, sanitized, sizeof(sanitized));
        printf("Sanitizovany dotaz: %s\n", sanitized);

        switch (threat_level) {
            case THREAT_SAFE:
                printf("\n[VYSLEDEK] Dotaz je bezpecny. Aplikuji na databazi.\n\n");
                db_execute_query(sanitized);
                break;
            case THREAT_WARNING:
                printf("\n[VYSLEDEK] Dotaz obsahuje podezrele prvky!\n");
                printf("Po sanitizaci aplikuji na databazi.\n\n");
                db_execute_query(sanitized);
                break;
            case THREAT_DANGEROUS:
                printf("\n[VYSLEDEK] Detekovan pokus o SQL Injection!\n");
                printf("Dotaz ZAMITNUT. Databaze neni ovlivnena.\n\n");
                break;
            default:
                printf("\n[ERROR] Neznama uroven hrozby.\n\n");
                break;
        }
    }

    db_cleanup();
    printf("Program ukoncen.\n");
    return 0;
}
