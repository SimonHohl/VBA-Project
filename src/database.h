#ifndef DATABASE_H
#define DATABASE_H

#define DB_MAX_ROWS    100
#define DB_MAX_FIELDS  10
#define DB_FIELD_LEN   128

typedef struct {
    char fields[DB_MAX_FIELDS][DB_FIELD_LEN];
    int field_count;
} db_row_t;

typedef struct {
    db_row_t rows[DB_MAX_ROWS];
    int row_count;
    int col_count;
    char col_names[DB_MAX_FIELDS][DB_FIELD_LEN];
    char table_name[DB_FIELD_LEN];
} db_table_t;

void db_init(void);
void db_cleanup(void);
void db_print_table(void);
void db_execute_query(const char *query);

/* Read-only accessors used by CUnit tests to verify db state */
int db_row_count(void);
const char *db_get_field(int row, int col);

#endif /* DATABASE_H */
