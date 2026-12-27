/**
 * @file
 * @brief The printer file reader's state and the helpers its two files
 *        share (prn_parse.c, prn_parse_ext.c).  Private to the module.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef PRN_PARSE_INT_H
#define PRN_PARSE_INT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Tokens of a line: the key, a sub-key or name, 40 values. */
#define PP_TOKENS (PRN_VALUES_MAX + 2u)

/** @brief What a function that reads a line returns: a code of the table in
 *         protocols/printers/README.md, E01 to E30.  uint8_t carries it. */
typedef enum {
    PP_OK        = 0,    /**< the line is taken */
    PP_E_SIZE    = 1,    /**< E01: the file is empty or too large */
    PP_E_BYTE    = 2,    /**< E02: a byte outside the set */
    PP_E_LINE    = 3,    /**< E03: a line too long */
    PP_E_LINES   = 4,    /**< E04: too many lines */
    PP_E_HEAD    = 5,    /**< E05: no first line of the format */
    PP_E_KEY     = 6,    /**< E06: an unknown key or sub-key */
    PP_E_VALUE   = 7,    /**< E07: a value out of its range or form */
    PP_E_TWICE   = 8,    /**< E08: a key twice */
    PP_E_NEEDS   = 9,    /**< E09: a required key missing or below its user */
    PP_E_TMPL    = 10,   /**< E10: too many templates or tokens in one */
    PP_E_PLACE   = 11,   /**< E11: an unknown placeholder or encoding */
    PP_E_RANGE   = 12,   /**< E12: a range that cannot lie inside its frame */
    PP_E_FIELD   = 13,   /**< E13: a field past its answer's min */
    PP_E_NAME    = 14,   /**< E14: an unknown template, field or variable */
    PP_E_JOB     = 15,   /**< E15: a job's steps in no order it can run */
    PP_E_END     = 16,   /**< E16: no `end`, or a line after it */
    PP_E_ID      = 17,   /**< E17: the id is not the file's name */
    PP_E_FRAG    = 18,   /**< E18: a fragment larger than the MTU carries */
    PP_E_SPEED   = 19,   /**< E19: a speed table out of order */
    PP_E_MATCH   = 20,   /**< E20: no `match` line */
    PP_E_DOT0    = 21,   /**< E21: `dot0` not at right angles to `feed` */
    PP_E_DATA    = 22,   /**< E22: `{data}` missing, twice or out of place */
    PP_E_ROWS    = 23,   /**< E23: `rows` with `chunk` or `compress` */
    PP_E_STEP    = 24,   /**< E24: a step whose lines do not fit together */
    PP_E_RELINK  = 25,   /**< E25: `relink` to a step not in the print job */
    PP_E_ABORT   = 26,   /**< E26: `abort` not in the print job's order */
    PP_E_ROLL    = 27,   /**< E27: `roll source` without its rolls or fields */
    PP_E_COUNT   = 28,   /**< E28: too many answers, fields, errors or steps */
    PP_E_CHARS   = 29,   /**< E29: a name with a character outside its set */
    PP_E_ROOM    = 30,   /**< E30: a table over its capacity */
    PP_OTHER     = 255   /**< the key is none this function reads */
} pp_ret_t;

/** @brief Keys that appear once, as bits of pp_t.seen. */
typedef enum {
    K_ID = 0,   /**< `id` */
    K_NAME,     /**< `name` */
    K_VERSION,  /**< `version` */
    K_LICENCE,  /**< `licence` */
    K_SERVICE,  /**< `service` */
    K_CCCD,     /**< `cccd` */
    K_MTU,      /**< `mtu_min` */
    K_CONN,     /**< `conn` */
    K_HEAD,     /**< `head_dots` */
    K_DOTS,     /**< `dots_mm` */
    K_LINE,     /**< `line` */
    K_FEED,     /**< `label feed` */
    K_DOT0,     /**< `label dot0` */
    K_ALIGN,    /**< `label align` */
    K_MARGIN,   /**< `label margin` */
    K_RSOURCE,  /**< `roll source` */
    K_RLIMITS,  /**< `roll limits` */
    K_DENSITY,  /**< `density` */
    K_PSIZE,    /**< `page size` */
    K_PLINES,   /**< `page lines` */
    K_PHEAD,    /**< `page head` */
    K_PFLAGS,   /**< `page flags` */
    K_COMPRESS, /**< `compress` */
    K_CSIZE,    /**< `chunk size` */
    K_CPAD,     /**< `chunk pad` */
    K_CMAX,     /**< `chunk max` */
    K_CFRAME,   /**< `chunk frame` */
    K_ROWS,     /**< `rows` */
    K_WCMD,     /**< `write cmd` */
    K_WDATA,    /**< `write data` */
    K_SPEED,    /**< `table speed` */
    K_RXJOIN,   /**< `rx join` */
    K_RXTAIL,   /**< `rx tail` */
    K_RXCHECK,  /**< `rx check` */
    K_RXKEY,    /**< `rx key` */
    K_QUERY,    /**< `job query` */
    K_PRINT,    /**< `job print` */
    K_ABORT,    /**< `abort` */
    K_RELINKMS, /**< `relink_ms` */
    K_ANSWERMS, /**< `answer_ms` */
    K_VERDICT,  /**< `verdict` */
    K_CMD,      /**< `chr cmd` */
    K_WREFUSED, /**< `write refused` */
    K_COUNT /**< number of keys */
} pp_key_t;

/** @brief Step sub-keys that appear once, as bits of pp_t.sub. */
typedef enum {
    S_SEND = 0, /**< `send` */
    S_DATA,     /**< `data` */
    S_WAIT,     /**< `wait` */
    S_EXPECT,   /**< `expect` */
    S_POLL,     /**< `poll` */
    S_UNTIL,    /**< `until` */
    S_WITHIN,   /**< `within` */
    S_TRIES,    /**< `tries` */
    S_ELSE,     /**< `else` */
    S_FLAGS,    /**< `flags` */
    S_RELINK,   /**< `relink` */
    S_ROLL,     /**< `roll` */
    S_DELAY     /**< `delay` */
} pp_sub_t;

/** @brief The reader's state: about 300 bytes. */
typedef struct {
    prn_spec_t *s;                 /**< the spec being filled */
    const char *fname;             /**< the file's name, or NULL */
    char line[PRN_LINE_MAX + 1u];  /**< the line, NUL-terminated */
    uint8_t at[PP_TOKENS];         /**< each token's offset in line */
    uint8_t len[PP_TOKENS];        /**< each token's length */
    uint8_t nt;                    /**< tokens */
    uint16_t lineno;               /**< the line's number */
    uint64_t seen;                 /**< pp_key_t bits */
    uint16_t sub;                  /**< pp_sub_t bits of the open step */
    bool in_step;                  /**< a step is open */
    uint16_t step_line;            /**< its line */
    uint16_t relink_line[PRN_STEPS]; /**< each step's relink line */
    uint16_t dot0_line;            /**< label dot0 */
    uint16_t rsource_line;         /**< roll source */
    uint8_t nmatch_kind[4];        /**< match lines by prn_mkind_t */
} pp_t;

/** @brief A token's text; p->len[i] bytes, not NUL-terminated. */
#define PP_T(p, i) (&(p)->line[(p)->at[(i)]])

/**
 * @brief Whether token @p i is @p word.
 * @param p    the state
 * @param i    the token
 * @param word the word
 * @return true when equal
 */
bool pp_is(const pp_t *p, unsigned i, const char *word);

/**
 * @brief Read a number from text: decimal or 0x hexadecimal, at most 10
 *        characters.
 * @param t  the text
 * @param n  its length
 * @param lo the least value
 * @param hi the largest value
 * @param v  set to the value
 * @return PP_OK, or PP_E_VALUE (E07) when it is no number or out of range
 */
uint8_t pp_num_text(const char *t, size_t n, uint32_t lo, uint32_t hi,
                    uint32_t *v);

/**
 * @brief Read token @p i as a number, decimal or 0x hexadecimal, at most
 *        10 characters.
 * @param p  the state
 * @param i  the token
 * @param lo the least value
 * @param hi the largest value
 * @param v  set to the value
 * @return PP_OK, or PP_E_VALUE (E07) when it is no number or out of range
 */
uint8_t pp_num(const pp_t *p, unsigned i, uint32_t lo, uint32_t hi,
               uint32_t *v);

/**
 * @brief Read hexadecimal bytes: two digits each.
 * @param t   the text
 * @param n   its length
 * @param out the bytes
 * @param max room in @p out
 * @return the bytes read, 0 when the text is not 2 to 2 x max digits
 */
unsigned pp_hex(const char *t, size_t n, uint8_t *out, unsigned max);

/**
 * @brief The first @p c in @p n bytes of @p t.
 * @param t the text
 * @param n its length
 * @param c the character
 * @return its offset, or @p n when it is not there
 */
size_t pp_find(const char *t, size_t n, char c);

/**
 * @brief Whether a key was seen; mark it seen.
 * @param p the state
 * @param k the key
 * @return PP_OK, or PP_E_TWICE (E08) when it was seen before
 */
uint8_t pp_once(pp_t *p, pp_key_t k);

/**
 * @brief Mark a key seen and hold the line to a token count.
 * @param p        the state
 * @param k        the key
 * @param nt       the count
 * @param at_least the count is a least count
 * @return PP_OK, PP_E_TWICE (E08) when seen before, or PP_E_VALUE
 *         (E07) for another count
 */
uint8_t pp_once_n(pp_t *p, pp_key_t k, unsigned nt, bool at_least);

/**
 * @brief Whether a key was seen.
 * @param p the state
 * @param k the key
 * @return true when seen
 */
bool pp_has(const pp_t *p, pp_key_t k);

/**
 * @brief The index of token @p i in a NULL-ended word list.
 * @param p     the state
 * @param i     the token
 * @param words the list
 * @return the index, or -1
 */
int pp_tok_word(const pp_t *p, unsigned i, const char *const *words);

/**
 * @brief Read the page keys: size, lines, head, flags (prn_parse_img.c).
 * @param p the state, the line in p->line
 * @return PP_OK, a PP_E_* code, or PP_OTHER for another key
 */
uint8_t pp_page(pp_t *p);

/**
 * @brief Read compress, rows and the chunk keys (prn_parse_img.c).
 * @param p the state, the line in p->line
 * @return PP_OK, a PP_E_* code, or PP_OTHER for another key
 */
uint8_t pp_frames(pp_t *p);

/**
 * @brief Read token @p i as a code a file may name: COVER to ROLL but
 *        WRITE and LINK, and SENT where @p sent allows it
 *        (prn_parse_ext.c).
 * @param p    the state
 * @param i    the token
 * @param sent SENT is taken
 * @param c    set to the prn_err_t value
 * @return PP_OK, or PP_E_VALUE (E07)
 */
uint8_t pp_code(const pp_t *p, unsigned i, bool sent, uint8_t *c);

/**
 * @brief Read write cmd, write data, write refused and table speed
 *        (prn_parse_img.c).
 * @param p the state, the line in p->line
 * @return PP_OK, a PP_E_* code, or PP_OTHER for another key
 */
uint8_t pp_writes(pp_t *p);

/**
 * @brief Read the rx keys: join, tail, check, key (prn_parse_img.c).
 * @param p the state, the line in p->line
 * @return PP_OK, a PP_E_* code, or PP_OTHER for another key
 */
uint8_t pp_rx(pp_t *p);

/**
 * @brief Read relink_ms and answer_ms (prn_parse_img.c).
 * @param p the state, the line in p->line
 * @return PP_OK, a PP_E_* code, or PP_OTHER for another key
 */
uint8_t pp_times(pp_t *p);

/**
 * @brief Read a line of a template, answer, field, error, step, job,
 *        abort, verdict or step sub-line (prn_parse_ext.c).
 * @param p the state; p->nt >= 1
 * @return PP_OK, a PP_E_* code, or PP_OTHER when the key is none of these
 */
uint8_t pp_line_ext(pp_t *p);

/**
 * @brief Close the open step: its lines must fit together (E24).
 * @param p the state
 * @return PP_OK or a PP_E_* code
 */
uint8_t pp_close_step(pp_t *p);

/**
 * @brief Resolve the relink targets named by name and check the roll
 *        source against the fields, at `end`.
 * @param p    the state
 * @param line set to the line of a refusal
 * @return PP_OK or a PP_E_* code
 */
uint8_t pp_finish_ext(pp_t *p, uint16_t *line);

/**
 * @brief Read a template's tokens from token @p from on.
 * @param p     the state
 * @param from  the first token
 * @param ctx   where it is used: 0 tmpl, 1 page head, 2 chunk frame,
 *              3 rows, 4 rx check
 * @param max   tokens at most
 * @param seq   set to the run
 * @return PP_OK or a PP_E_* code
 */
uint8_t pp_tokens(pp_t *p, unsigned from, unsigned ctx, unsigned max,
                  prn_tseq_t *seq);

#define PP_C_TMPL   0u /**< pp_tokens() context: a named template */
#define PP_C_PAGE   1u /**< pp_tokens() context: the page head */
#define PP_C_CHUNK  2u /**< pp_tokens() context: the chunk frame */
#define PP_C_ROWS   3u /**< pp_tokens() context: the row frame */
#define PP_C_CHECK  4u /**< pp_tokens() context: the rx check */

/**
 * @brief Whether a run's ranges lie inside frames of @p lo and @p hi
 *        bytes and every length fits its encoding.
 * @param s   the spec
 * @param seq the run
 * @param lo  the shortest frame
 * @param hi  the longest frame
 * @return true when they do
 */
bool pp_ranges_ok(const prn_spec_t *s, prn_tseq_t seq, size_t lo,
                  size_t hi);

/**
 * @brief Bytes a run takes without its data token.
 * @param s   the spec
 * @param seq the run
 * @return the bytes
 */
size_t pp_fixed_len(const prn_spec_t *s, prn_tseq_t seq);

/** @brief Field names in prn_field_name_t order, NULL-ended. */
extern const char *const pp_fields[];
/** @brief Variable names in prn_var_t order from 1, NULL-ended. */
extern const char *const pp_vars[];

#ifdef __cplusplus
}
#endif

#endif /* PRN_PARSE_INT_H */
