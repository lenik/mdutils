#define _POSIX_C_SOURCE 200809L

#include <check.h>
#include <stdio.h>
#include <string.h>

#define main main_undertest
#include "../src/md-reindex.c"
#undef main

START_TEST(test_reindex_prefix_sequence) {
    FILE *out = tmpfile();
    char buf[256] = {0};
    const char *text = "## 1. section\n## 3. section\n";
    const char *expect = "## 1. section\n## 2. section\n";

    ck_assert_ptr_nonnull(out);
    ck_assert_int_eq(reindex_markdown_text(text, out), 0);
    rewind(out);

    ck_assert_uint_eq(fread(buf, 1, sizeof(buf) - 1, out), strlen(expect));
    ck_assert_str_eq(buf, expect);

    fclose(out);
}
END_TEST

START_TEST(test_single_numeric_heading_not_reindexed) {
    FILE *out = tmpfile();
    char buf[256] = {0};
    const char *text = "# 3 persons in the park\n";

    ck_assert_ptr_nonnull(out);
    ck_assert_int_eq(reindex_markdown_text(text, out), 0);
    rewind(out);
    ck_assert_uint_eq(fread(buf, 1, sizeof(buf) - 1, out), strlen(text));
    ck_assert_str_eq(buf, text);
    fclose(out);
}
END_TEST

START_TEST(test_suffix_pattern_reindexed) {
    FILE *out = tmpfile();
    char buf[256] = {0};
    const char *text = "# chapter 3\n# chapter 4\n";
    const char *expect = "# chapter 1\n# chapter 2\n";

    ck_assert_ptr_nonnull(out);
    ck_assert_int_eq(reindex_markdown_text(text, out), 0);
    rewind(out);
    ck_assert_uint_eq(fread(buf, 1, sizeof(buf) - 1, out), strlen(expect));
    ck_assert_str_eq(buf, expect);
    fclose(out);
}
END_TEST

START_TEST(test_head1_change_resets_head2_index) {
    FILE *out = tmpfile();
    char buf[512] = {0};
    const char *text = "# Alpha\n## 1. one\n## 9. two\n# Beta\n## 8. three\n## 3. four\n";
    const char *expect = "# Alpha\n## 1. one\n## 2. two\n# Beta\n## 1. three\n## 2. four\n";

    ck_assert_ptr_nonnull(out);
    ck_assert_int_eq(reindex_markdown_text(text, out), 0);
    rewind(out);
    ck_assert_uint_eq(fread(buf, 1, sizeof(buf) - 1, out), strlen(expect));
    ck_assert_str_eq(buf, expect);
    fclose(out);
}
END_TEST

static Suite *md_reindex_suite(void) {
    Suite *s = suite_create("md-reindex");
    TCase *tc_core = tcase_create("core");

    tcase_add_test(tc_core, test_reindex_prefix_sequence);
    tcase_add_test(tc_core, test_single_numeric_heading_not_reindexed);
    tcase_add_test(tc_core, test_suffix_pattern_reindexed);
    tcase_add_test(tc_core, test_head1_change_resets_head2_index);
    suite_add_tcase(s, tc_core);

    return s;
}

int main(void) {
    Suite *s = md_reindex_suite();
    SRunner *sr = srunner_create(s);
    int failed;

    srunner_run_all(sr, CK_NORMAL);
    failed = srunner_ntests_failed(sr);
    srunner_free(sr);
    return failed == 0 ? 0 : 1;
}
