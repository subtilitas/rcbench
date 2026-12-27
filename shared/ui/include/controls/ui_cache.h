/**
 * @file
 * @brief What is drawn: which framebuffers hold the picture a screen, or a
 *        part of one, would draw now.
 *
 * The panel turns two framebuffers over, so a picture is drawn once into
 * each and then stands.  A screen has one ui_cache_t for each part that it
 * draws on its own:
 *
 * @code
 * static void render(gfx_canvas_t *c, int buffer_index)
 * {
 *     if (ui_cache_holds(&v.drawn, buffer_index)) {
 *         return;
 *     }
 *     ...
 *     ui_cache_drew(&v.drawn, buffer_index, v.hold.down);
 * }
 * @endcode
 *
 * Whatever changes the picture calls ui_cache_forget(), or hands
 * ui_cache_key() a number that stands for all it shows.  The screen's
 * `invalidate` (ui_screen_t) forgets every one of its caches: the router
 * calls it after a change of theme or language, and after it drew over the
 * screen.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_UI_CACHE_H
#define RCBENCH_UI_CACHE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Framebuffers a picture is kept for: one more than the panel
 *         has. */
#define UI_CACHE_BUFFERS 3

/** @brief The framebuffers that hold a picture.  All zero: none does. */
typedef struct {
    uint8_t  mask;  /**< a bit per framebuffer that holds it   */
    uint32_t key;   /**< what it shows, by ui_cache_key()      */
} ui_cache_t;

/**
 * @brief The picture changed: no framebuffer holds it.
 * @param k The cache.
 */
void ui_cache_forget(ui_cache_t *k);

/**
 * @brief The number that stands for what the picture shows now: another one
 *        than the last forgets it.
 * @param k   The cache.
 * @param key The number.
 * @return true when it was another one.
 */
bool ui_cache_key(ui_cache_t *k, uint32_t key);

/**
 * @brief Whether a framebuffer holds the picture, so nothing is to be drawn.
 * @param k            The cache.
 * @param buffer_index The framebuffer.  One outside 0 to
 *                     UI_CACHE_BUFFERS - 1, a canvas of its own, holds none.
 * @return true when @p buffer_index holds the picture.
 */
bool ui_cache_holds(const ui_cache_t *k, int buffer_index);

/**
 * @brief A framebuffer was drawn into.
 * @param k            The cache.
 * @param buffer_index The framebuffer; one outside is not kept.
 * @param moving       The next frame shows something else, as while a hold
 *                     fills or flashes: no framebuffer holds the picture.
 */
void ui_cache_drew(ui_cache_t *k, int buffer_index, bool moving);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UI_CACHE_H */
