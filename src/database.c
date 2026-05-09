#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "database.h"

static db_table_t db;

/* Creates a demo 'users' table seeded with 3 rows for testing */
void db_init(void) {
    memset(&db, 0, sizeof(db));

    strncpy(db.table_name, "users", sizeof(db.table_name) - 1);
    db.table_name[sizeof(db.table_name) - 1] = '\0';

    db.col_count = 3;

    strncpy(db.col_names[0], "id", sizeof(db.col_names[0]) - 1);
    db.col_names[0][sizeof(db.col_names[0]) - 1] = '\0';

    strncpy(db.col_names[1], "username", sizeof(db.col_names[1]) - 1);
    db.col_names[1][sizeof(db.col_names[1]) - 1] = '\0';

    strncpy(db.col_names[2], "email", sizeof(db.col_names[2]) - 1);
    db.col_names[2][sizeof(db.col_names[2]) - 1] = '\0';

    /* seed data */
    db.row_count = 3;

    strncpy(db.rows[0].fields[0], "1", sizeof(db.rows[0].fields[0]) - 1);
    db.rows[0].fields[0][sizeof(db.rows[0].fields[0]) - 1] = '\0';

    strncpy(db.rows[0].fields[1], "admin", sizeof(db.rows[0].fields[1]) - 1);
    db.rows[0].fields[1][sizeof(db.rows[0].fields[1]) - 1] = '\0';

    strncpy(db.rows[0].fields[2], "admin@example.com", sizeof(db.rows[0].fields[2]) - 1);
    db.rows[0].fields[2][sizeof(db.rows[0].fields[2]) - 1] = '\0';
    db.rows[0].field_count = 3;

    strncpy(db.rows[1].fields[0], "2", sizeof(db.rows[1].fields[0]) - 1);
    db.rows[1].fields[0][sizeof(db.rows[1].fields[0]) - 1] = '\0';

    strncpy(db.rows[1].fields[1], "user1", sizeof(db.rows[1].fields[1]) - 1);
    db.rows[1].fields[1][sizeof(db.rows[1].fields[1]) - 1] = '\0';

    strncpy(db.rows[1].fields[2], "user1@example.com", sizeof(db.rows[1].fields[2]) - 1);
    db.rows[1].fields[2][sizeof(db.rows[1].fields[2]) - 1] = '\0';
    db.rows[1].field_count = 3;

    strncpy(db.rows[2].fields[0], "3", sizeof(db.rows[2].fields[0]) - 1);
    db.rows[2].fields[0][sizeof(db.rows[2].fields[0]) - 1] = '\0';

    strncpy(db.rows[2].fields[1], "user2", sizeof(db.rows[2].fields[1]) - 1);
    db.rows[2].fields[1][sizeof(db.rows[2].fields[1]) - 1] = '\0';

    strncpy(db.rows[2].fields[2], "user2@example.com", sizeof(db.rows[2].fields[2]) - 1);
    db.rows[2].fields[2][sizeof(db.rows[2].fields[2]) - 1] = '\0';
    db.rows[2].field_count = 3;
}

/* Wipes the table - called on shutdown */
void db_cleanup(void) {
    memset(&db, 0, sizeof(db));
}

/* Exposed only so CUnit tests can verify db state after queries */
int db_row_count(void) {
    return db.row_count;
}

/* Same purpose as db_row_count - lets tests check field values; NULL on out-of-range */
const char *db_get_field(int row, int col) {
    if (row < 0 || row >= db.row_count) return NULL;
    if (col < 0 || col >= db.rows[row].field_count) return NULL;
    return db.rows[row].fields[col];
}

/* Returns column index by name (case-insensitive), -1 if not found */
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

/* Prints the table header (name + column names) */
static void db_print_header(void) {
    printf("  Tabulka: %s\n", db.table_name);
    for (int c = 0; c < db.col_count; c++) {
        printf("%-15s", db.col_names[c]);
    }
    printf("\n");
    printf("-------------------------------------------------\n");
}

/* Prints a single row */
static void db_print_row(int r) {
    for (int c = 0; c < db.rows[r].field_count; c++) {
        printf("%-15s", db.rows[r].fields[c]);
    }
    printf("\n");
}

/* Naive WHERE parser - splits 'column = value' and filters rows */
static void db_select_where(const char *where_clause) {
    char col[DB_FIELD_LEN] = {0};
    char val[DB_FIELD_LEN] = {0};
    const char *p = where_clause;

    while (*p == ' ') p++;

    /* column name up to first space or '=' */
    size_t i = 0;
    while (*p && *p != ' ' && *p != '=' && i < sizeof(col) - 1) {
        col[i++] = *p++;
    }
    col[i] = '\0';

    while (*p == ' ' || *p == '=') p++;

    /* value - either quoted, or up to the next space */
    int in_quotes = 0;
    i = 0;
    if (*p == '\'') {
        in_quotes = 1;
        p++;
    }
    while (*p && i < sizeof(val) - 1) {
        if (in_quotes && *p == '\'') {
            if (*(p + 1) == '\'') {
                val[i++] = '\'';
                p += 2;
            } else {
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

/* Prints the whole table */
void db_print_table(void) {
    db_print_header();
    for (int r = 0; r < db.row_count; r++) {
        db_print_row(r);
    }
    printf("  (%d radku)\n", db.row_count);
}

/* Decides by the first keyword whether to run SELECT or INSERT */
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

        /* find VALUES (...) */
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

        /* read comma-separated values up to ')' */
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
