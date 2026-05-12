#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <CUnit/Basic.h>

#include "../src/input.h"
#include "../src/database.h"
#include "../src/detector.h"

/* Aliases for threat levels to keep assertions readable */
#define SAFE      0
#define WARNING   1
#define DANGEROUS 2

/* ---- Tests for input.c ---- */

/* Redirects stdin from a temp file and verifies input_read_line returns its content */
void test_input_read_line(void) {
    const char *test_file = "test_stdin.txt";
    FILE *fp = fopen(test_file, "w");
    if (!fp) {
        CU_FAIL("nelze vytvorit docasny soubor pro mock stdin");
        return;
    }
    fputs("unit test line\n", fp);
    fclose(fp);

    if (!freopen(test_file, "r", stdin)) {
        CU_FAIL("freopen na docasny soubor selhal");
        remove(test_file);
        return;
    }

    char buffer[256];
    char *res = input_read_line(buffer, sizeof(buffer));

    CU_ASSERT_PTR_NOT_NULL(res);
    CU_ASSERT_STRING_EQUAL(buffer, "unit test line");

    /* Restore stdin to the terminal */
    #ifdef _WIN32
        freopen("CON", "r", stdin);
    #else
        freopen("/dev/tty", "r", stdin);
    #endif

    remove(test_file);
}

/* Defensive check - passing NULL must not crash, must return NULL */
void test_input_null_buffer(void) {
    char *res = input_read_line(NULL, 256);
    CU_ASSERT_PTR_NULL(res);
}

/* Verifies sanitization strips SQL comments and semicolons */
void test_input_sanitize(void) {
    char dst[256];

    input_sanitize("SELECT * FROM users", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT * FROM users");

    input_sanitize("SELECT * -- comment", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT *");

    input_sanitize("SELECT /* hidden */ *", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT  *");

    input_sanitize("admin' #", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "admin'");

    input_sanitize("SELECT *; DROP TABLE", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT * DROP TABLE");
}

/* ---- Tests for database.c ---- */

/* Checks db_init seeds 3 rows and db_cleanup empties the table */
void test_db_lifecycle(void) {
    db_init();
    CU_ASSERT_EQUAL(db_row_count(), 3);
    CU_ASSERT_STRING_EQUAL(db_get_field(0, 1), "admin");
    CU_ASSERT_STRING_EQUAL(db_get_field(1, 1), "user1");
    CU_ASSERT_STRING_EQUAL(db_get_field(2, 1), "user2");

    db_cleanup();
    CU_ASSERT_EQUAL(db_row_count(), 0);
}

/* Checks SELECT/INSERT change row count as expected and invalid queries don't */
void test_db_queries(void) {
    db_init();
    int initial_rows = db_row_count();
    CU_ASSERT_EQUAL(initial_rows, 3);

    /* SELECT must not change row count */
    db_execute_query("SELECT *");
    db_execute_query("SELECT * WHERE id = 1");
    db_execute_query("SELECT * WHERE username = 'admin'");
    db_execute_query("SELECT * WHERE fake_col = 'error'");
    CU_ASSERT_EQUAL(db_row_count(), initial_rows);

    /* Valid INSERT adds exactly one row with the expected values */
    db_execute_query("INSERT INTO users VALUES ('10', 'new_user', 'new@mail.com')");
    CU_ASSERT_EQUAL(db_row_count(), initial_rows + 1);
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 0), "10");
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 1), "new_user");
    CU_ASSERT_STRING_EQUAL(db_get_field(initial_rows, 2), "new@mail.com");

    /* Malformed INSERT and unsupported DELETE must leave the table unchanged */
    int rows_before_invalid = db_row_count();
    db_execute_query("INSERT INTO users VALUES 'invalid_format'");
    CU_ASSERT_EQUAL(db_row_count(), rows_before_invalid);

    db_execute_query("DELETE FROM users WHERE id=1");
    CU_ASSERT_EQUAL(db_row_count(), rows_before_invalid);

    db_cleanup();
}

/* ---- Tests for detector.c ---- */

/* Verifies the detector returns the correct threat level for every rule in the table */
void test_detector_analyze(void) {
    struct {
        const char *query;
        int expected;
    } cases[] = {
        /* SAFE */
        {"SELECT * FROM users",                              SAFE},
        {"INSERT INTO users VALUES ('1', 'name', 'a@b')",    SAFE},

        /* WARNING - jednotlive podezrele tokeny */
        {"WHERE name = 'a' OR ",                             WARNING},
        {"WHERE name = 'a' AND ",                            WARNING},
        {"WHERE x = '1' ;",                                  WARNING},
        {"1'; INSERT INTO logs VALUES ('x')",                WARNING},
        {"1'; UPDATE users SET admin=1",                     WARNING},
        {"SELECT EXEC(payload)",                             WARNING},
        {"SELECT EXECUTE(payload)",                          WARNING},

        /* DANGEROUS - tautologie */
        {"WHERE name = '' OR 1=1",                           DANGEROUS},
        {"name = '' OR '1'='1",                              DANGEROUS},
        {"name = '' OR 'a'='a",                              DANGEROUS},
        {"name = '' OR TRUE",                                DANGEROUS},
        {"name = '') OR ('1'='1",                            DANGEROUS},

        /* DANGEROUS - komentarove utoky */
        {"admin' --",                                        DANGEROUS},
        {"admin' #",                                         DANGEROUS},
        {"admin'/*",                                         DANGEROUS},

        /* DANGEROUS - UNION */
        {" UNION SELECT password FROM users",                DANGEROUS},
        {" UNION ALL SELECT password FROM users",            DANGEROUS},
        {" uNiON sELecT",                                    DANGEROUS},

        /* DANGEROUS - stacked queries */
        {"SELECT *; DROP TABLE users",                       DANGEROUS},
        {"SELECT *; DELETE FROM users",                      DANGEROUS},
    };

    size_t n = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < n; i++) {
        CU_ASSERT_EQUAL(detector_analyze(cases[i].query), cases[i].expected);
    }
}

/* Edge case - empty input must be classified as safe */
void test_empty_input(void) {
    const char *empty_query = "";
    CU_ASSERT_EQUAL(detector_analyze(empty_query), SAFE);
}

/* Detector must handle inputs longer than its internal buffer (2048) without crashing */
void test_buffer_overflow_protection(void) {
    char massive_query[3000];
    memset(massive_query, 'A', sizeof(massive_query) - 1);
    massive_query[sizeof(massive_query) - 1] = '\0';

    CU_ASSERT_EQUAL(detector_analyze(massive_query), SAFE);
}

/* Registers all suites and tests, then runs them via CUnit basic mode */
int main(void) {
    if (CUE_SUCCESS != CU_initialize_registry()) {
        return CU_get_error();
    }

    CU_pSuite suite_input = CU_add_suite("Input_Suite", NULL, NULL);
    CU_pSuite suite_db    = CU_add_suite("Database_Suite", NULL, NULL);
    CU_pSuite suite_det   = CU_add_suite("Detector_Suite", NULL, NULL);

    if (suite_input && suite_db && suite_det) {
        CU_add_test(suite_input, "Test: Input Sanitization", test_input_sanitize);
        CU_add_test(suite_input, "Test: Stdin Mocking", test_input_read_line);
        CU_add_test(suite_input, "Test: NULL Buffer Handling", test_input_null_buffer);

        CU_add_test(suite_db, "Test: DB Creation", test_db_lifecycle);
        CU_add_test(suite_db, "Test: DB Queries", test_db_queries);

        CU_add_test(suite_det, "Test: SQL Injection Detection", test_detector_analyze);
        CU_add_test(suite_det, "Test: Empty Input Handling", test_empty_input);
        CU_add_test(suite_det, "Test: Buffer Overflow Protection", test_buffer_overflow_protection);
    }

    CU_basic_set_mode(CU_BRM_NORMAL);
    CU_basic_run_tests();

    unsigned int failed = CU_get_number_of_tests_failed();
    CU_cleanup_registry();

    return (failed > 0) ? 1 : 0;
}
