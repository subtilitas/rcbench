/**
 * @file
 * @brief Release-candidate versions: MAJOR.MINOR.PATCH-rcN, N 1 to 255.
 *
 * The failure under test is a version that is read, ordered or written
 * wrong: an rc out of form taken ("rc0", "rc256", "rc01", "-RC1", "rc1"
 * without the dash, text after it), an rc ordered above its final release
 * or below the release before it, a release list whose rc is passed over
 * on TESTING or whose draft rc is offered, a name or a download URL
 * without the rc, and a version of the old form that no longer parses.
 * Each bound is tested on both sides.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "fw_image.h"
#include "fw_release.h"
#include "rcbench_version.h"

/** @brief fw_version_t from its four parts. */
static fw_version_t ver(unsigned maj, unsigned min, unsigned pat, unsigned rc)
{
    return (fw_version_t){ (uint16_t)maj, (uint16_t)min, (uint16_t)pat,
                           (uint16_t)rc };
}

/** @brief fw_release_parse_version() over a terminated text. */
static bool rel(const char *s, fw_version_t *v)
{
    return fw_release_parse_version(s, strlen(s), v);
}

TEST_CASE(an_rc_version_parses_at_its_bounds)
{
    fw_version_t v = ver(9, 9, 9, 9);
    CHECK(fw_version_parse("0.24.0-rc1", FW_TEXT_MAX, &v));
    CHECK_EQ(v.major, 0u);
    CHECK_EQ(v.minor, 24u);
    CHECK_EQ(v.patch, 0u);
    CHECK_EQ(v.rc, 1u);
    CHECK(fw_version_parse("0.24.0-rc255", FW_TEXT_MAX, &v));
    CHECK_EQ(v.rc, 255u);
    CHECK(fw_version_parse("65535.65535.65535-rc255", FW_TEXT_MAX, &v));
    CHECK_EQ(v.patch, 65535u);
    CHECK_EQ(v.rc, FW_VERSION_RC_MAX);
    CHECK(rel("0.24.0-rc1", &v));
    CHECK_EQ(v.rc, 1u);
    CHECK(rel("0.24.0-rc10", &v));
    CHECK_EQ(v.rc, 10u);
    CHECK(rel("65535.65535.65535-rc255", &v));
    CHECK_EQ(v.rc, 255u);
}

TEST_CASE(a_version_of_the_old_form_parses_as_a_final_release)
{
    fw_version_t v = ver(9, 9, 9, 9);
    CHECK(fw_version_parse("0.23.18", FW_TEXT_MAX, &v));
    CHECK_EQ(v.minor, 23u);
    CHECK_EQ(v.patch, 18u);
    CHECK_EQ(v.rc, 0u);
    v = ver(9, 9, 9, 9);
    CHECK(rel("0.23.18", &v));
    CHECK_EQ(v.rc, 0u);
    /* The end of the field ends the text as a NUL does. */
    CHECK(fw_version_parse("0.24.0-rc12", 10u, &v));
    CHECK_EQ(v.rc, 1u);
}

TEST_CASE(an_rc_out_of_form_is_refused_by_both_parsers)
{
    static const char *const bad[] = {
        "0.24.0-rc0",      /* rc 0 is the final release, never written */
        "0.24.0-rc256",    /* the bound + 1 */
        "0.24.0-rc999",
        "0.24.0-rc1000",
        "0.24.0-rc01",     /* a leading zero */
        "0.24.0-rc00",
        "0.24.0-RC1",      /* upper case */
        "0.24.0-Rc1",
        "0.24.0rc1",       /* no dash */
        "0.24.0.rc1",
        "0.24.0_rc1",
        "0.24.0-rc",       /* no number */
        "0.24.0-",
        "0.24.0-rc1a",     /* text after it */
        "0.24.0-rc1-rc2",
        "0.24.0-rc1 ",
        "0.24.0-rc1.0",
        "0.24.0-rc+1",
        "0.24.0-rc-1",
        "0.24.0-beta1",
        "0.24-rc1",        /* a part missing */
        "-rc1",
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        fw_version_t v = ver(7, 7, 7, 7);
        if (fw_version_parse(bad[i], FW_TEXT_MAX, &v) || rel(bad[i], &v)) {
            T_FAIL("%s parsed", bad[i]);
        }
        CHECK_EQ(v.major, 7u);
        CHECK_EQ(v.rc, 7u);
    }
}

TEST_CASE(an_rc_sorts_below_its_release_and_above_the_one_before)
{
    const fw_version_t order[] = {
        ver(0, 22, 9, 0),
        ver(0, 23, 0, 1),
        ver(0, 23, 0, 0),
        ver(0, 23, 18, 0),
        ver(0, 23, 19, 1),
        ver(0, 23, 19, 2),
        ver(0, 23, 19, 255),
        ver(0, 23, 19, 0),
        ver(0, 24, 0, 1),
        ver(0, 24, 0, 2),
        ver(0, 24, 0, 10),
        ver(0, 24, 0, 0),
        ver(0, 24, 1, 1),
        ver(0, 24, 1, 0),
        ver(1, 0, 0, 1),
        ver(1, 0, 0, 0),
    };
    const size_t n = sizeof(order) / sizeof(order[0]);
    for (size_t i = 0; i < n; ++i) {
        for (size_t k = 0; k < n; ++k) {
            const int c = fw_version_cmp(order[i], order[k]);
            const int want = (i < k) ? -1 : (i > k) ? 1 : 0;
            if ((c < 0 ? -1 : c > 0 ? 1 : 0) != want) {
                T_FAIL("%zu against %zu: %d", i, k, c);
            }
        }
    }
}

TEST_CASE(the_base_compare_leaves_the_rc_out)
{
    CHECK_EQ(fw_version_cmp_base(ver(0, 24, 0, 1), ver(0, 24, 0, 0)), 0);
    CHECK_EQ(fw_version_cmp_base(ver(0, 24, 0, 3), ver(0, 24, 0, 1)), 0);
    CHECK(fw_version_cmp_base(ver(0, 24, 0, 1), ver(0, 23, 18, 0)) > 0);
    CHECK(fw_version_cmp_base(ver(0, 23, 18, 0), ver(0, 24, 0, 2)) < 0);
}

TEST_CASE(a_version_is_written_with_its_rc)
{
    char t[FW_VERSION_TEXT_MAX];
    CHECK(fw_version_format(ver(0, 24, 0, 1), t, sizeof(t)));
    CHECK_STR_EQ(t, "0.24.0-rc1");
    CHECK(fw_version_format(ver(0, 23, 18, 0), t, sizeof(t)));
    CHECK_STR_EQ(t, "0.23.18");
    /* The longest text fills FW_VERSION_TEXT_MAX with its terminator, and
     * a byte less does not take it. */
    CHECK(fw_version_format(ver(65535, 65535, 65535, 255), t, sizeof(t)));
    CHECK_STR_EQ(t, "65535.65535.65535-rc255");
    CHECK_EQ(strlen(t) + 1u, FW_VERSION_TEXT_MAX);
    CHECK(!fw_version_format(ver(65535, 65535, 65535, 255), t,
                             FW_VERSION_TEXT_MAX - 1u));
    CHECK(!fw_version_format(ver(0, 1, 2, 0), NULL, 8u));
    CHECK(!fw_version_format(ver(0, 1, 2, 0), t, 0u));
    /* The text reads back as the version it came from. */
    fw_version_t back;
    CHECK(fw_version_format(ver(3, 4, 5, 6), t, sizeof(t)));
    CHECK(fw_version_parse(t, sizeof(t), &back));
    CHECK_EQ(fw_version_cmp(back, ver(3, 4, 5, 6)), 0);
    CHECK_EQ(back.rc, 6u);
}

TEST_CASE(the_release_names_and_urls_carry_the_rc)
{
    const fw_version_t v = ver(0, 24, 0, 1);
    char t[FW_REL_VER_TEXT], n[FW_REL_NAME_MAX], s[FW_REL_SIG_NAME_MAX];
    char url[160];
    fw_release_version_text(v, t);
    CHECK_STR_EQ(t, "0.24.0-rc1");
    fw_release_image_name(v, n);
    CHECK_STR_EQ(n, "rcbench-panel-p4-v0.24.0-rc1.bin");
    fw_release_sig_name(v, s);
    CHECK_STR_EQ(s, "rcbench-panel-p4-v0.24.0-rc1.bin.sig");
    CHECK(fw_release_url(v, n, url, sizeof(url)));
    CHECK_STR_EQ(url, FW_REL_DL_PREFIX
                 "v0.24.0-rc1/rcbench-panel-p4-v0.24.0-rc1.bin");
    /* The widest version fills each buffer to its last byte. */
    const fw_version_t big = ver(65535, 65535, 65535, 255);
    fw_release_version_text(big, t);
    CHECK_EQ(strlen(t) + 1u, FW_REL_VER_TEXT);
    fw_release_image_name(big, n);
    CHECK_STR_EQ(n, "rcbench-panel-p4-v65535.65535.65535-rc255.bin");
    CHECK_EQ(strlen(n) + 1u, FW_REL_NAME_MAX);
    fw_release_sig_name(big, s);
    CHECK_EQ(strlen(s) + 1u, FW_REL_SIG_NAME_MAX);
    /* A final release's names stay as they were. */
    fw_release_image_name(ver(0, 23, 18, 0), n);
    CHECK_STR_EQ(n, "rcbench-panel-p4-v0.23.18.bin");
}

TEST_CASE(the_latest_redirect_may_name_an_rc)
{
    fw_version_t v;
    const char ok[] = FW_REL_TAG_PREFIX "v0.24.0-rc1";
    CHECK_EQ(fw_release_parse_tag(ok, strlen(ok), false, &v), FW_REL_OK);
    CHECK_EQ(v.minor, 24u);
    CHECK_EQ(v.rc, 1u);
    const char big[] = FW_REL_TAG_PREFIX "v65535.65535.65535-rc255";
    CHECK_EQ(fw_release_parse_tag(big, strlen(big), false, &v), FW_REL_OK);
    CHECK_EQ(v.rc, 255u);
    const char rc0[] = FW_REL_TAG_PREFIX "v0.24.0-rc0";
    CHECK_EQ(fw_release_parse_tag(rc0, strlen(rc0), false, &v),
             FW_REL_VERSION);
    const char rc256[] = FW_REL_TAG_PREFIX "v0.24.0-rc256";
    CHECK_EQ(fw_release_parse_tag(rc256, strlen(rc256), false, &v),
             FW_REL_VERSION);
    /* A byte past the longest tag is too long before it is read. */
    const char longer[] = FW_REL_TAG_PREFIX "v65535.65535.65535-rc2555";
    CHECK_EQ(fw_release_parse_tag(longer, strlen(longer), false, &v),
             FW_REL_LONG);
}

/** @brief Scan an answer whole; the highest release and the result. */
static fw_rel_err_t scan(const char *text, fw_version_t *v)
{
    fw_rel_scan_t s;
    fw_release_scan_init(&s);
    (void)fw_release_scan_feed(&s, (const uint8_t *)text, strlen(text));
    return fw_release_scan_end(&s, v);
}

TEST_CASE(testing_is_offered_an_rc_when_it_is_the_highest)
{
    fw_version_t v = ver(0, 0, 0, 0);
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc1\",\"draft\":false},"
                  "{\"tag_name\":\"v0.23.18\",\"draft\":false}]", &v),
             FW_REL_OK);
    CHECK_EQ(fw_version_cmp(v, ver(0, 24, 0, 1)), 0);
    CHECK(fw_release_offered(v, ver(0, 23, 18, 0), true));
    /* The final release after its rc is higher, by date or not. */
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc2\",\"draft\":false},"
                  "{\"tag_name\":\"v0.24.0\",\"draft\":false},"
                  "{\"tag_name\":\"v0.24.0-rc1\",\"draft\":false}]", &v),
             FW_REL_OK);
    CHECK_EQ(fw_version_cmp(v, ver(0, 24, 0, 0)), 0);
    /* rc2 over rc1, and rc10 over rc9. */
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc9\",\"draft\":false},"
                  "{\"tag_name\":\"v0.24.0-rc10\",\"draft\":false}]", &v),
             FW_REL_OK);
    CHECK_EQ(v.rc, 10u);
}

TEST_CASE(a_draft_rc_is_passed_over)
{
    fw_version_t v = ver(0, 0, 0, 0);
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc1\",\"draft\":true},"
                  "{\"tag_name\":\"v0.23.18\",\"draft\":false}]", &v),
             FW_REL_OK);
    CHECK_EQ(fw_version_cmp(v, ver(0, 23, 18, 0)), 0);
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc1\",\"draft\":true}]", &v),
             FW_REL_TAG_NONE);
}

TEST_CASE(an_rc_out_of_form_in_the_list_is_passed_over)
{
    fw_version_t v;
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc0\",\"draft\":false}]", &v),
             FW_REL_VERSION);
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-RC1\",\"draft\":false}]", &v),
             FW_REL_VERSION);
    /* Beside a readable release, passed over. */
    CHECK_EQ(scan("[{\"tag_name\":\"v0.24.0-rc0\",\"draft\":false},"
                  "{\"tag_name\":\"v0.23.18\",\"draft\":false}]", &v),
             FW_REL_OK);
    CHECK_EQ(v.patch, 18u);
    /* The longest tag is read; a byte more is not a tag this build
     * reads. */
    CHECK_EQ(scan("[{\"tag_name\":\"v65535.65535.65535-rc255\","
                  "\"draft\":false}]", &v), FW_REL_OK);
    CHECK_EQ(v.rc, 255u);
    CHECK_EQ(scan("[{\"tag_name\":\"v65535.65535.65535-rc2555\","
                  "\"draft\":false}]", &v), FW_REL_VERSION);
}

TEST_CASE(never_an_older_version_and_never_the_same)
{
    /* An rc of the release that runs, or of an older one, is not offered. */
    CHECK(!fw_release_offered(ver(0, 24, 0, 1), ver(0, 24, 0, 0), true));
    CHECK(!fw_release_offered(ver(0, 24, 0, 1), ver(0, 24, 0, 1), true));
    CHECK(!fw_release_offered(ver(0, 24, 0, 1), ver(0, 24, 0, 2), true));
    CHECK(fw_release_offered(ver(0, 24, 0, 2), ver(0, 24, 0, 1), true));
    CHECK(fw_release_offered(ver(0, 24, 0, 0), ver(0, 24, 0, 2), true));
    CHECK(fw_release_offered(ver(0, 24, 1, 1), ver(0, 24, 0, 0), true));
}

TEST_CASE(the_version_string_carries_the_rc_of_the_header)
{
    char want[FW_VERSION_TEXT_MAX];
    CHECK(fw_version_format(ver(RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR,
                                RCBENCH_VERSION_PATCH, RCBENCH_VERSION_RC),
                            want, sizeof(want)));
    CHECK_STR_EQ(RCBENCH_VERSION_STRING, want);
    CHECK(RCBENCH_VERSION_RC >= 0
          && RCBENCH_VERSION_RC <= (int)FW_VERSION_RC_MAX);
    fw_version_t v;
    CHECK(fw_version_parse(RCBENCH_VERSION_STRING, FW_TEXT_MAX, &v));
    CHECK_EQ(v.rc, (unsigned)RCBENCH_VERSION_RC);
}

int main(void)
{
    RUN(an_rc_version_parses_at_its_bounds);
    RUN(a_version_of_the_old_form_parses_as_a_final_release);
    RUN(an_rc_out_of_form_is_refused_by_both_parsers);
    RUN(an_rc_sorts_below_its_release_and_above_the_one_before);
    RUN(the_base_compare_leaves_the_rc_out);
    RUN(a_version_is_written_with_its_rc);
    RUN(the_release_names_and_urls_carry_the_rc);
    RUN(the_latest_redirect_may_name_an_rc);
    RUN(testing_is_offered_an_rc_when_it_is_the_highest);
    RUN(a_draft_rc_is_passed_over);
    RUN(an_rc_out_of_form_in_the_list_is_passed_over);
    RUN(never_an_older_version_and_never_the_same);
    RUN(the_version_string_carries_the_rc_of_the_header);
    return test_summary("fw_version_rc");
}
