#include <string.h>
#include <CUnit/CUnit.h>
#include "../src/input.h"

/* ===== input_sanitize: basic passthrough ===== */

void test_sanitize_passthrough_plain(void) {
    char dst[256];
    input_sanitize("SELECT * FROM users", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT * FROM users");
}

void test_sanitize_passthrough_empty(void) {
    char dst[256];
    input_sanitize("", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "");
}

/* ===== input_sanitize: double-dash comment removal ===== */

void test_sanitize_double_dash_at_end(void) {
    char dst[256];
    input_sanitize("admin' --", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "admin'");
}

void test_sanitize_double_dash_with_trailing(void) {
    char dst[256];
    input_sanitize("' OR 1=1 -- some comment", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "' OR 1=1");
}

/* ===== input_sanitize: block comment removal ===== */

void test_sanitize_block_comment(void) {
    char dst[256];
    input_sanitize("SELECT /*comment*/ * FROM users", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT  * FROM users");
}

void test_sanitize_block_comment_unclosed(void) {
    char dst[256];
    input_sanitize("SELECT /* unclosed", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT");
}

/* ===== input_sanitize: semicolon removal ===== */

void test_sanitize_semicolon_simple(void) {
    char dst[256];
    input_sanitize("; DROP TABLE users", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, " DROP TABLE users");
}

void test_sanitize_semicolon_middle(void) {
    char dst[256];
    input_sanitize("SELECT 1; DELETE FROM x", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "SELECT 1 DELETE FROM x");
}

void test_sanitize_multiple_semicolons(void) {
    char dst[256];
    input_sanitize("a;b;c", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "abc");
}

/* ===== input_sanitize: hash comment removal ===== */

void test_sanitize_hash_comment(void) {
    char dst[256];
    input_sanitize("admin' # comment here", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "admin'");
}

/* ===== input_sanitize: trailing whitespace removal ===== */

void test_sanitize_trailing_spaces(void) {
    char dst[256];
    input_sanitize("hello   ", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "hello");
}

void test_sanitize_trailing_after_comment(void) {
    char dst[256];
    input_sanitize("admin' -- stuff ", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "admin'");
}

/* ===== input_sanitize: combined patterns ===== */

void test_sanitize_combined_semicolon_and_comment(void) {
    char dst[256];
    input_sanitize("; DROP TABLE users --", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, " DROP TABLE users");
}

void test_sanitize_combined_all(void) {
    char dst[256];
    input_sanitize("a;b/*c*/d#e", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "abd");
}

/* ===== input_sanitize: dst_size boundary ===== */

void test_sanitize_small_buffer(void) {
    char dst[5];
    input_sanitize("Hello World", dst, sizeof(dst));
    /* Should truncate to 4 chars + null */
    CU_ASSERT_EQUAL(strlen(dst), 4);
    CU_ASSERT_STRING_EQUAL(dst, "Hell");
}

void test_sanitize_exact_fit(void) {
    char dst[6];
    input_sanitize("Hello", dst, sizeof(dst));
    CU_ASSERT_STRING_EQUAL(dst, "Hello");
}

CU_TestInfo input_tests[] = {
    /* Passthrough */
    {"passthrough_plain",                test_sanitize_passthrough_plain},
    {"passthrough_empty",                test_sanitize_passthrough_empty},
    /* Double-dash */
    {"double_dash_at_end",               test_sanitize_double_dash_at_end},
    {"double_dash_with_trailing",        test_sanitize_double_dash_with_trailing},
    /* Block comments */
    {"block_comment",                    test_sanitize_block_comment},
    {"block_comment_unclosed",           test_sanitize_block_comment_unclosed},
    /* Semicolons */
    {"semicolon_simple",                 test_sanitize_semicolon_simple},
    {"semicolon_middle",                 test_sanitize_semicolon_middle},
    {"multiple_semicolons",              test_sanitize_multiple_semicolons},
    /* Hash */
    {"hash_comment",                     test_sanitize_hash_comment},
    /* Trailing whitespace */
    {"trailing_spaces",                  test_sanitize_trailing_spaces},
    {"trailing_after_comment",           test_sanitize_trailing_after_comment},
    /* Combined */
    {"combined_semicolon_and_comment",   test_sanitize_combined_semicolon_and_comment},
    {"combined_all",                     test_sanitize_combined_all},
    /* Buffer boundary */
    {"small_buffer",                     test_sanitize_small_buffer},
    {"exact_fit",                        test_sanitize_exact_fit},
    CU_TEST_INFO_NULL,
};
