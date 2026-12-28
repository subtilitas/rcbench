/**
 * @file
 * @brief The host stack's answer to each action of an rcnode controller, as a
 *        node would give it: connect, discover the service, the
 *        characteristics and the descriptors, subscribe, read, write.
 *
 * Included in the middle of a rig, after its own pieces: the type `rig_t`
 * with `tok_conn`, the handles `AR_*`, and the functions `ev()`, `feed()`,
 * `chr()` and `write()` that turn a call into an event of the controller
 * under test.  The rigs of srv_rig.h and test_ang_node.c share this one.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/**
 * @brief Answer one action as the host stack and a node would.
 * @param g The rig.
 * @param a The action the controller asked for.
 */
static inline void act(rig_t *g, const bleu_act_t *a)
{
    bleu_evt_t e;
    switch (a->kind) {
    case BLEU_ACT_CONNECT:
        g->tok_conn = a->token;
        e = ev(BLEU_EV_CONNECT, a->token);
        e.h1 = 40u;
        e.h3 = 400u;
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_SVC:
        e = ev(BLEU_EV_SVC, a->token);
        e.h1 = 0x0010u;
        e.h2 = 0x0019u;
        feed(g, &e);
        e = ev(BLEU_EV_SVC_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_CHRS:
        chr(g, a->token, RCNODE_ID_STREAM, AR_STREAM_VAL, BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_STATUS, AR_STATUS_VAL,
            BLEU_PROP_READ | BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_CONTROL, AR_CONTROL_VAL,
            BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR);
        chr(g, a->token, RCNODE_ID_INFO, AR_INFO_VAL, BLEU_PROP_READ);
        e = ev(BLEU_EV_CHR_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_DSCS:
        e = ev(BLEU_EV_DSC, a->token);
        e.h1 = AR_STREAM_CCCD;
        e.data[0] = 0x02u;
        e.data[1] = 0x29u;
        e.len = 2u;
        feed(g, &e);
        e = ev(BLEU_EV_DSC_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_MTU:
        e = ev(BLEU_EV_MTU, a->token);
        e.h1 = 247u;
        feed(g, &e);
        break;
    case BLEU_ACT_SUBSCRIBE:
        e = ev(BLEU_EV_WRITE_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_READ: {
        rcnode_info_t i;
        memset(&i, 0, sizeof i);
        i.hdr.type = RCNODE_T_INFO;
        i.proto = g->proto;
        i.role = g->role;
        i.board = g->board;
        i.addr[0] = 0x10u;
        i.addr[1] = 0x3Au;
        e = ev(BLEU_EV_READ, a->token);
        e.len = (uint8_t)rcnode_enc_info(&i, e.data, sizeof e.data);
        feed(g, &e);
        break;
    }
    case BLEU_ACT_WRITE:
    case BLEU_ACT_WRITE_NR:
        write(g, a);
        break;
    case BLEU_ACT_DISCONNECT:
        e = ev(BLEU_EV_DISCONNECT, g->tok_conn);
        e.status = 0x216u;
        feed(g, &e);
        break;
    default:
        break;
    }
}
