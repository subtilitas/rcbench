/**
 * @file
 * @brief A port reference: which IOmcu (input/output microcontroller) a
 *        port is on, what kind of port it is and its number, with the
 *        names the screens show for it.
 *
 * The panel drives two IOmcus: its own (LOCAL) and the servo node's
 * (NODE), reached over Bluetooth LE.  A local port is a servo output by
 * its GPIO (general-purpose input/output) or a programming port 1 to 4; a
 * node port is one of the node's servo outputs S1 to S9.
 *
 * SET_SERVO_TARGET holds a reference as one number:
 *
 * | Value   | Reference                         |
 * | ------- | --------------------------------- |
 * | 0       | LOCAL OUTPUT: the SERVO PWM pins  |
 * | 1 to 4  | LOCAL PROG port 1 to 4            |
 * | 5 to 13 | NODE S1 to S9                     |
 *
 * A panel built before node ports reads 5 to 13 as out of range, which is
 * 0 (settings.c).
 *
 * Names: compact `NODE S3` (EN) and `MODUL S3` (DE), at most 8 cells, for
 * the PORT button, the footer, the alert band and the port list; full
 * `SERVO NODE S3 GPIO 18` and `SERVO MODUL S3 GPIO 18`, at most 22 cells,
 * with the GPIO from the node board's catalogue (out_bind.h): board 4
 * S1 to S9 = GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32; board 3 J1 to J9 =
 * GPIO 16 to 32 in steps of 2.  `NODE` never starts a local pin's name.
 *
 * No state of its own, no drawing; a local port takes its name from the
 * bench's board (port_name.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The node's servo outputs: S1 to S9. */
#define PORT_REF_NODE_PORTS 9u
/** @brief SET_SERVO_TARGET of NODE S1; NODE Sk is this + k - 1. */
#define PORT_REF_TARGET_NODE_FIRST 5
/** @brief SET_SERVO_TARGET of NODE S9. */
#define PORT_REF_TARGET_NODE_LAST 13
/** @brief The most local programming ports a target names. */
#define PORT_REF_PROG_PORTS 4u
/** @brief No GPIO: a board or a port the catalogue does not name. */
#define PORT_REF_NO_GPIO 0xFFu

/** @brief Which IOmcu a port is on. */
typedef enum {
    PORT_IOMCU_LOCAL = 0, /**< the panel's own, on CAN */
    PORT_IOMCU_NODE,      /**< the servo node's, over Bluetooth LE */
} port_iomcu_t;

/** @brief What kind of port. */
typedef enum {
    PORT_KIND_OUTPUT = 0, /**< a local servo output; index is its GPIO, or
                               PORT_REF_NO_GPIO for the SERVO PWM pins as a
                               set (target 0) */
    PORT_KIND_PROG,       /**< a local programming port; index 1 to 4 */
    PORT_KIND_NODE_S,     /**< a node servo output; index 1 to 9 */
} port_kind_t;

/** @brief Where a port is. */
typedef struct {
    uint8_t iomcu; /**< port_iomcu_t */
    uint8_t kind;  /**< port_kind_t */
    uint8_t index; /**< as port_kind_t says */
} port_ref_t;

/**
 * @brief The reference of node port S @p k.
 * @param k   1 to 9.
 * @param out Receives it; untouched when @p k is out of range.
 * @return true for 1 to 9; false for 0, 10 and up or a NULL @p out.
 */
bool port_ref_node(unsigned k, port_ref_t *out);

/**
 * @brief Whether @p r names a port that exists: its IOmcu matches its kind
 *        and its index is in range.
 * @param r The reference; NULL is not valid.
 * @return true when valid.
 */
bool port_ref_valid(const port_ref_t *r);

/**
 * @brief The reference SET_SERVO_TARGET @p target holds.
 * @param target 0 to 13.
 * @param out    Receives it.
 * @return false for any other value or a NULL @p out.
 */
bool port_ref_from_target(int target, port_ref_t *out);

/**
 * @brief The SET_SERVO_TARGET value of @p r.
 * @param r The reference.
 * @return 0 to 13; -1 for a reference no target holds (a local output by
 *         its GPIO, an invalid one).
 */
int port_ref_to_target(const port_ref_t *r);

/**
 * @brief The node port SET_SERVO_TARGET @p target names.
 * @param target The setting's value.
 * @return 1 to 9; 0 for a local target or a value out of range.
 */
unsigned port_ref_target_node(int target);

/**
 * @brief The GPIO of node port S @p k on node board @p board, from the
 *        board's catalogue.
 * @param board The node IOmcu's board: 3 or 4 (outbind_board_id_t).
 * @param k     1 to 9.
 * @return The GPIO; PORT_REF_NO_GPIO for another board or @p k.
 */
uint8_t port_ref_node_gpio(uint8_t board, unsigned k);

/**
 * @brief The compact name of @p r in the language in force: `NODE S3`
 *        (`MODUL S3`), `PROG PORT 2` or `J1-2 PROG PORT`, `GPIO 4` or `J2-2`
 *        (port_name.h); "" for an invalid one or
 *        the SERVO PWM pins as a set.
 * @param r    The reference.
 * @param out  Receives the text; NULL writes nothing.
 * @param size The bytes at @p out.
 * @return The length written.
 */
size_t port_ref_compact(const port_ref_t *r, char *out, size_t size);

/**
 * @brief The full name of @p r: a node port with its board's GPIO,
 *        `SERVO NODE S3 GPIO 18` (`SERVO MODUL S3 GPIO 18`), or
 *        `SERVO NODE S3` where @p board names no GPIO; a local port as
 *        port_ref_compact() names it.
 * @param r     The reference.
 * @param board The node IOmcu's board, 0 when not known.
 * @param out   Receives the text; NULL writes nothing.
 * @param size  The bytes at @p out.
 * @return The length written.
 */
size_t port_ref_full(const port_ref_t *r, uint8_t board, char *out,
                     size_t size);

/**
 * @brief `protocol pins node-ports` in at most @p cells characters: the
 *        local pins of @p pins ("GPIO 2"), then the node ports of @p node
 *        ("NODE S3"), as many as fit, then "+N" for the rest:
 *        `SERVO PWM GPIO 2 NODE S3`, `SERVO PWM GPIO 2 +2`.
 *
 * With nothing to list, or no room for one name and the count after the
 * protocol, the protocol alone; with a NULL or empty @p protocol, the
 * ports alone.
 *
 * @param out      Receives the text; NULL writes nothing.
 * @param size     The bytes at @p out.
 * @param protocol The protocol's name.
 * @param pins     Local pins, bit n for GPIO n.
 * @param node     Node ports, bit k - 1 for S k (S1 to S9).
 * @param cells    The most characters: 25 on the PORT button.
 * @return The length written.
 */
size_t port_ref_list(char *out, size_t size, const char *protocol,
                     uint64_t pins, uint16_t node, unsigned cells);

#ifdef __cplusplus
}
#endif
