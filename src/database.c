#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "database.h"

static db_table_t db;

void db_init(void) {
    memset(&db, 0, sizeof(db));
    strcpy(db.table_name, "users");
    db.col_count = 3;
    strcpy(db.col_names[0], "id");
    strcpy(db.col_names[1], "username");
    strcpy(db.col_names[2], "email");

    /* Seed data */
    db.row_count = 3;
    strcpy(db.rows[0].fields[0], "1");
    strcpy(db.rows[0].fields[1], "admin");
    strcpy(db.rows[0].fields[2], "admin@example.com");
    db.rows[0].field_count = 3;

    strcpy(db.rows[1].fields[0], "2");
    strcpy(db.rows[1].fields[1], "user1");
    strcpy(db.rows[1].fields[2], "user1@example.com");
    db.rows[1].field_count = 3;

    strcpy(db.rows[2].fields[0], "3");
    strcpy(db.rows[2].fields[1], "user2");
    strcpy(db.rows[2].fields[2], "user2@example.com");
    db.rows[2].field_count = 3;
}

void db_cleanup(void) {
    memset(&db, 0, sizeof(db));
}

static int find_column(const char *name) {
    char lower_name[DB_FIELD_LEN];
    for (size_t i = 0; i < sizeof(lower_name) - 1 && name[i]; i++) {
        lower_name[i] = (char)tolower((unsigned char)name[i]);
        lower_name[i + 1] = '\0';
    }
    for (int c = 0; c < db.col_count; c++) {
        char lower_col[DB_FIELD_LEN];
        for (size_t i = 0; i < sizeof(lower_col) - 1 && db.col_names[c][i]; i++) {
            lower_col[i] = (char)tolower((unsigned char)db.col_names[c][i]);
            lower_col[i + 1] = '\0';
        }
        if (strcmp(lower_col, lower_name) == 0) {
            return c;
        }
    }
    return -1;
}

static void db_print_header(void) {
    printf("  Tabulka: %s\n", db.table_name);
    for (int c = 0; c < db.col_count; c++) {
        printf("%-15s", db.col_names[c]);
    }
    printf("\n");
    printf("-------------------------------------------------\n");
}

static void db_print_row(int r) {
    for (int c = 0; c < db.rows[r].field_count; c++) {
        printf("%-15s", db.rows[r].fields[c]);
    }
    printf("\n");
}

static void db_select_where(const char *where_clause) {
    char col[DB_FIELD_LEN] = {0};
    char val[DB_FIELD_LEN] = {0};
    const char *p = where_clause;

    /* Preskocime mezery */
    while (*p == ' ') p++;

    /* Nacteme nazev sloupce */
    size_t i = 0;
    while (*p && *p != ' ' && *p != '=' && i < sizeof(col) - 1) {
        col[i++] = *p++;
    }
    col[i] = '\0';

    /* Preskocime mezery a '=' */
    while (*p == ' ' || *p == '=') p++;

    /* Nacteme hodnotu (s nebo bez uvozovek, podpora escapovanych '' z sanitizace) */
    int in_quotes = 0;
    i = 0;
    if (*p == '\'') {
        in_quotes = 1;
        p++;
    }
    while (*p && i < sizeof(val) - 1) {
        if (in_quotes && *p == '\'') {
            if (*(p + 1) == '\'') {
                /* Escapovana uvozovka '' -> ' */
                val[i++] = '\'';
                p += 2;
            } else {
                /* Konec hodnoty */
                p++;
                break;
            }
        } else if (!in_quotes && *p == ' ') {
            break;
        } else {
            val[i++] = *p++;
        }
    }
    val[i] = '\0';

    int col_idx = find_column(col);
    if (col_idx < 0) {
        printf("  [DB] Sloupec '%s' neexistuje.\n", col);
        return;
    }

    db_print_header();
    int found = 0;
    for (int r = 0; r < db.row_count; r++) {
        if (strcmp(db.rows[r].fields[col_idx], val) == 0) {
            db_print_row(r);
            found++;
        }
    }
    if (found == 0) {
        printf("  (Zadne vysledky)\n");
    } else {
        printf("  (%d vysledku)\n", found);
    }
}

void db_print_table(void) {
    db_print_header();
    for (int r = 0; r < db.row_count; r++) {
        db_print_row(r);
    }
    printf("  (%d radku)\n", db.row_count);
}

void db_execute_query(const char *query) {
    char lower[2048];

    for (size_t i = 0; i < sizeof(lower) - 1 && query[i]; i++) {
        lower[i] = (char)tolower((unsigned char)query[i]);
        lower[i + 1] = '\0';
    }

    if (strncmp(lower, "select", 6) == 0) {
        printf("  [DB] Provadim SELECT dotaz...\n");
        const char *where_pos = strstr(lower, "where");
        if (where_pos != NULL) {
            size_t offset = (size_t)(where_pos - lower);
            db_select_where(query + offset + 5);
        } else {
            db_print_table();
        }
    } else if (strncmp(lower, "insert", 6) == 0) {
        printf("  [DB] Provadim INSERT dotaz...\n");
        if (db.row_count >= DB_MAX_ROWS) {
            printf("  [DB] Tabulka je plna.\n");
            return;
        }

        /* Hledame VALUES (...) */
        const char *vals_pos = strstr(lower, "values");
        if (vals_pos == NULL) {
            printf("  [DB] Chybi VALUES klauzule.\n");
            return;
        }

        size_t offset = (size_t)(vals_pos - lower);
        const char *p = query + offset + 6;
        while (*p == ' ') p++;
        if (*p != '(') {
            printf("  [DB] Chybi '(' za VALUES.\n");
            return;
        }
        p++;

        int field_idx = 0;
        while (*p && *p != ')' && field_idx < DB_MAX_FIELDS) {
            while (*p == ' ' || *p == ',') p++;
            if (*p == ')') break;

            size_t i = 0;
            int q = 0;
            if (*p == '\'') { q = 1; p++; }
            while (*p && i < DB_FIELD_LEN - 1) {
                if (q && *p == '\'') { p++; break; }
                if (!q && (*p == ',' || *p == ')' || *p == ' ')) break;
                db.rows[db.row_count].fields[field_idx][i++] = *p++;
            }
            db.rows[db.row_count].fields[field_idx][i] = '\0';
            field_idx++;
        }

        db.rows[db.row_count].field_count = field_idx;
        db.row_count++;
        printf("  [DB] Radek pridan.\n");
    } else {
        printf("  [DB] Neznamy typ dotazu. Podporovane: SELECT, INSERT\n");
    }
}
