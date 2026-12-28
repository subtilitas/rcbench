/**
 * @file
 * @brief gfx_key.h: the published values of 32-bit FNV-1a, each step's
 *        order, a text without its NUL, and no text at all.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "gfx_key.h"

/* The test vectors of the hash's authors: "", "a", "foobar". */
TEST_CASE(a_text_has_the_published_fnv_1a_value)
{
    CHECK_EQ(gfx_key_text(GFX_KEY_SEED, ""), 0x811C9DC5u);
    CHECK_EQ(gfx_key_text(GFX_KEY_SEED, "a"), 0xE40C292Cu);
    CHECK_EQ(gfx_key_text(GFX_KEY_SEED, "foobar"), 0xBF9CF968u);
    CHECK_EQ(gfx_key_text(GFX_KEY_SEED, NULL), GFX_KEY_SEED);
}

TEST_CASE(bytes_and_a_text_are_one_step_a_byte)
{
    const uint8_t b[3] = { 'f', 'o', 'o' };
    uint32_t k = GFX_KEY_SEED;
    for (unsigned i = 0u; i < 3u; ++i) {
        k = gfx_key_word(k, b[i]);
    }
    CHECK_EQ(gfx_key_bytes(GFX_KEY_SEED, b, sizeof(b)), k);
    CHECK_EQ(gfx_key_text(GFX_KEY_SEED, "foo"), k);
    CHECK_EQ(gfx_key_bytes(GFX_KEY_SEED, b, 0u), GFX_KEY_SEED);
    /* The NUL counts as bytes only. */
    CHECK(gfx_key_bytes(GFX_KEY_SEED, "foo", 4u) != k);
}

TEST_CASE(words_are_taken_whole_and_in_order)
{
    const uint32_t v[2] = { 0x12345678u, 1u };
    const uint32_t turned[2] = { 1u, 0x12345678u };
    CHECK_EQ(gfx_key_words(GFX_KEY_SEED, v, 2u),
             gfx_key_word(gfx_key_word(GFX_KEY_SEED, v[0]), v[1]));
    CHECK_EQ(gfx_key_words(GFX_KEY_SEED, v, 0u), GFX_KEY_SEED);
    CHECK(gfx_key_words(GFX_KEY_SEED, v, 2u)
          != gfx_key_words(GFX_KEY_SEED, turned, 2u));
    CHECK(gfx_key_words(GFX_KEY_SEED, v, 1u)
          != gfx_key_bytes(GFX_KEY_SEED, v, sizeof(v[0])));
}

int main(void)
{
    RUN(a_text_has_the_published_fnv_1a_value);
    RUN(bytes_and_a_text_are_one_step_a_byte);
    RUN(words_are_taken_whole_and_in_order);
    return test_summary("gfx_key");
}
