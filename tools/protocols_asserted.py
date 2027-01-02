"""The limits a module under protocols/ shares with the project.

The table tools/check_protocols.py holds the callers' `_Static_assert`s to:
module, file, conditions.  It holds data and no rule.

SPDX-License-Identifier: MIT
"""

# The caller-side `_Static_assert` files of each module: the files outside
# protocols/ with an assertion that names a macro or enumerator of the
# module's public headers.  Paths are relative to the repository root.
ASSERTED = {
    "bleota": {
        "firmware/panel/main/panel_devupd.c": (
            "UPD_DEV_COUNT == BLEOTA_KIND_NODE_BAL"
            " && UPD_DEV_DIAL == BLEOTA_KIND_DIAL - 1"
            " && UPD_DEV_PNODE == BLEOTA_KIND_NODE_POWER - 1"
            " && UPD_DEV_BAL == BLEOTA_KIND_NODE_BAL - 1",
        ),
        "shared/devupd/devimg.c": (
            "DEVIMG_DIAL == BLEOTA_KIND_DIAL"
            " && DEVIMG_PNODE == BLEOTA_KIND_NODE_POWER"
            " && DEVIMG_BAL == BLEOTA_KIND_NODE_BAL"
            " && DEVIMG_PNODE_S3 == BLEOTA_KIND_NODE_POWER_S3"
            " && DEVIMG_DIAL_K518 == BLEOTA_KIND_DIAL_K518"
            " && DEVIMG_NODE_WS185 == BLEOTA_KIND_NODE_WS185"
            " && DEVIMG_HOLE_C6147 == BLEOTA_KIND_NODE_C6147"
            " && DEVIMG_NODE_WS169 == BLEOTA_KIND_NODE_WS169",
            "DEVIMG_COUNT == BLEOTA_KIND_MAX + 1u",
        ),
        "shared/devupd/devupd_client.c": (
            "BLEOTA_CTRL_MAX <= BLEU_WRITE_MAX",
            "BLEOTA_LEN_STATUS <= BLEU_EVT_DATA",
        ),
    },
    "bleuart": {
        "shared/plane/plane.c": (
            "PLANE_ADDR_SIZE == BLEU_ADDR_TEXT_MAX",
        ),
        "shared/label/prn_index_build.c": (
            "PRN_INDEX_MAX < BLEU_MATCH_NONE",
        ),
        "firmware/panel/main/panel_ble.c": (
            "BLEU_EVT_DATA >= BLE_HS_ADV_MAX_SZ",
            "BLE_HS_HCI_ERR(BLE_ERR_CONN_LIMIT) == BLEU_STATUS_CONN_LIMIT",
            "BLE_HS_HCI_ERR(BLE_ERR_MEM_CAPACITY) == BLEU_STATUS_MEM_CAP",
        ),
        "firmware/panel/main/panel_blec.c": (
            "PANEL_BLEC_COUNT <= BLEU_HUB_CLIENTS",
        ),
        "firmware/panel/main/panel_devupd.c": (
            "PANEL_BLEC_UPD < BLEU_OWNER_MAX",
        ),
        "shared/devupd/devupd_client.c": (
            "BLEOTA_CTRL_MAX <= BLEU_WRITE_MAX",
            "BLEOTA_LEN_STATUS <= BLEU_EVT_DATA",
            "DEVUPD_CHR_DATA < BLEU_CHR_MAX",
        ),
        "shared/ui/wireless/imu_ble.c": (
            "BLEU_ADDR_TEXT_MAX <= IMU_ADDR_MAX",
            "BLEU_NAME_MAX <= IMU_NAME_MAX",
            "BLEU_FOUND_MAX <= IMU_FOUND_MAX",
            "WIT_CMD_LEN <= BLEU_WRITE_MAX",
        ),
        "shared/node_link/node_cfg_link.c": (
            "RCNODE_CONFIG_LEN <= BLEU_EVT_DATA",
            "RCNODE_PWR_FRONT_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        "shared/ui/wireless/dial_ctl.c": (
            "DIAL_BLE_OWNER < BLEU_OWNER_MAX",
            "DK_LEN_INFO <= BLEU_PARAM_MAX",
            "DK_PKT_MAX <= BLEU_WRITE_MAX",
        ),
        "shared/node_link/rnode_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_PKT_MAX <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "RNODE_ADDR_MAX == BLEU_ADDR_TEXT_MAX",
            "RNODE_NAME_MAX == BLEU_NAME_MAX",
            "RNODE_FOUND_MAX == BLEU_FOUND_MAX",
        ),
        "shared/ui/wireless/pnode_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_PKT_MAX <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "PNODE_BLE_OWNER < BLEU_OWNER_MAX",
            "PNODE_ADDR_MAX == BLEU_ADDR_TEXT_MAX",
            "PNODE_NAME_MAX == BLEU_NAME_MAX",
            "PNODE_FOUND_MAX == BLEU_FOUND_MAX",
        ),
        "shared/ui/wireless/bal_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_BAL_REPORT_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "BAL_BLE_OWNER < BLEU_OWNER_MAX",
        ),
        "shared/ui/wireless/ang_node.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_ANG_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "ANG_BLE_OWNER < BLEU_OWNER_MAX",
        ),
        "shared/node_link/srv_node.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_SRV_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "SRV_BLE_OWNER < BLEU_OWNER_MAX",
            "RCNODE_SRV_PW_LEN <= BLEU_EVT_DATA",
        ),
        # The servo node's long packets come in events of BLEU_EVT_DATA.
        "shared/node_link/srv_win.c": (
            "SRV_WIN_SLICE == BLEU_EVT_DATA",
        ),
        # A SRV_TUN is one long write.
        "shared/node_link/srv_tun.c": (
            "RCNODE_TUN_MAX <= BLEU_WRITE_EXT_MAX",
        ),
        # The printer's central: its owner in a token, a command in one
        # long write, an address in the view's printer field.
        "shared/label/print_ctl.c": (
            "PRINT_BLE_OWNER < BLEU_OWNER_MAX",
            "PRN_CMD_MAX <= BLEU_WRITE_EXT_MAX",
            "PRINT_NAME_SIZE >= BLEU_ADDR_TEXT_MAX",
        ),
    },
    "btline": {
        "shared/outputs/bustel_port.c": (
            "SPORT_POLL_BYTES <= BTL_TX_MAX"
            " && SPORT_ANSWER_MAX < BTL_RX_MAX",
        ),
    },
    "crsf": {
        "shared/outputs/rx_frames.c": (
            "RX_FRAMES_TIMES >= CRSF_FRAME_MAX",
        ),
    },
    "dialknob": {
        "shared/ui/wireless/dial_ctl.c": (
            "DK_LEN_INFO <= BLEU_PARAM_MAX",
            "DK_PKT_MAX <= BLEU_WRITE_MAX",
        ),
        "shared/ui/wireless/dial_stream.c": (
            "DK_K_SCALE - DK_K_SCREEN + 1u == 8u",
        ),
    },
    "dshot": {
        "firmware/iomcu/src/outputs_hw.c": (
            "OUT_DSHOT_MAX_PINS >= OUT_MAX_SLOTS + LINK_PG_PORTS_MAX",
        ),
    },
    "la": {
        # LA_CTL stages the request's 4 pins and 8 pattern bytes.
        "shared/outputs/la_page.c": (
            "LA_MAX_PINS == 4u",
            "LA_PATTERN_MAX == 8u",
        ),
        # LA_CTL's END is the session's la_end_t.
        "shared/outputs/la_page_run.c": (
            "(int)LA_END_NONE == (int)LINK_LA_END_NONE "
            "&& (int)LA_END_FULL == (int)LINK_LA_END_FULL "
            "&& (int)LA_END_STOP == (int)LINK_LA_END_STOP "
            "&& (int)LA_END_ARMED == (int)LINK_LA_END_ARMED "
            "&& (int)LA_END_TIMEOUT == (int)LINK_LA_END_TIMEOUT "
            "&& (int)LA_END_PIN == (int)LINK_LA_END_PIN",
        ),
    },
    "kst": {
        "shared/bench/kst_link.c": (
            "KST_REG_COUNT == 2u * LINK_KS_IMAGE_REGS",
        ),
        "shared/outputs/kst_port.c": (
            "KST_SES_OK == 0 && KST_SES_BUSY == 1",
            "KST_SES_ERR_NO_SERVO == 4 && KST_SES_ERR_NOT_IN_MODE == 5 "
            "&& KST_SES_ERR_READ == 6 && KST_SES_ERR_NO_BACKUP == 7 "
            "&& KST_SES_ERR_FINGERPRINT == 8 && KST_SES_ERR_LOCKED == 9 "
            "&& KST_SES_ERR_BAD_PLAN == 10 "
            "&& KST_SES_ERR_UNCONFIRMED == 11 "
            "&& KST_SES_ERR_CHANGED == 12 "
            "&& KST_SES_ERR_WRITE_FAILED == 13 "
            "&& KST_SES_ERR_ROLLED_BACK == 14 && KST_SES_ERR_TORN == 15 "
            "&& KST_SES_ERR_UNINTENDED == 16 && KST_SES_ERR_VERIFY == 17 "
            "&& KST_SES_ERR_DRIVER == 18 && KST_SES_ERR_ABORTED == 19",
            "KST_F_COUNT <= 64",
            "KST_REG_COUNT == 2u * LINK_KS_IMAGE_REGS",
            "LINK_KST_RESULT_SUPPLY > KST_SES_ERR_NO_PLAN",
        ),
        "shared/ui/prog_servo/kst_panel_draw.c": (
            "KST_PORT_STOP_MS + KST_PORT_LOW_MS + KST_ENTRY_LOW_US / 1000u "
            "== 250u",
        ),
    },
    "escwire": {
        "shared/outputs/esc_port.c": (
            "LINK_ED_BLOCK_BYTES * 4u == EW_PAGE_MAX",
            "LINK_ED_BLOCK_BYTES * 4u == EW_E32_MUSIC_MAX + 1u",
            "EW_ID_NAME_MAX + 1u <= LINK_ED_BLOCK_BYTES - 4u",
            "(int)LINK_ESC_LINE_PARK == (int)EW_LINE_PARK "
            "&& (int)LINK_ESC_LINE_HIGH == (int)EW_LINE_HIGH "
            "&& (int)LINK_ESC_LINE_UP == (int)EW_LINE_UP "
            "&& (int)LINK_ESC_LINE_LOW == (int)EW_LINE_LOW",
        ),
    },
    "hitec": {
        "shared/bench/hitec_link.c": (
            "(int)HITEC_DEC_ENTRY == (int)LINK_HITEC_DEC_ENTRY "
            "&& (int)HITEC_DEC_LISTEN == (int)LINK_HITEC_DEC_LISTEN "
            "&& (int)HITEC_DEC_D == (int)LINK_HITEC_DEC_D "
            "&& (int)HITEC_DEC_C == (int)LINK_HITEC_DEC_C",
        ),
        "shared/outputs/hitec_port.c": (
            "LINK_HT_BYTES + HITEC_RX_MAX / 2 == LINK_HT_DATA",
            "HITEC_RX_MAX == 16 && HITEC_TX_MAX == 8",
            "(int)LINK_HITEC_RX_PULL_UP == (int)HITEC_RX_PULL_UP "
            "&& (int)LINK_HITEC_RX_PRECHARGE == (int)HITEC_RX_PRECHARGE",
        ),
        "shared/outputs/page_console.c": (
            "sizeof(k_rx) / sizeof(k_rx[0]) == (size_t)HITEC_RX_ERR_SUM + 1u",
        ),
    },
    "i2c_txq": {
        "firmware/iomcu/src/sense_i2c.c": (
            "SENSE_I2C_HZ == I2C_TXQ_HZ",
            "SENSE_I2C_TIMEOUT_US == I2C_TXQ_TIMEOUT_US",
            "SENSE_I2C_IDLE_US == I2C_TXQ_SETTLE_US",
            "SENSE_I2C_PROBE_US == I2C_TXQ_PROBE_US",
            "SENSE_I2C_CLEAR_HALF_US == I2C_TXQ_CLEAR_HALF_US",
            "SENSE_I2C_CLEAR_STRETCH_US == I2C_TXQ_CLEAR_STRETCH_US",
        ),
    },
    "openyge": {
        "shared/outputs/yge_port.c": (
            "LINK_YD_COUNT * 2u == OPENYGE_MAX_PARAMS",
        ),
        "shared/bench/include/yge_link.h": (
            "YGE_LINK_VALUES_MAX == OPENYGE_MAX_PARAMS",
        ),
    },
    "passthru": {
        "shared/outputs/pass_page.c": (
            "LINK_PA_CHANNELS == PASS_CHANNELS",
        ),
    },
    "sport": {
        "shared/outputs/bustel_port.c": (
            "LINK_BT_SPORT_IDS == SPORT_IDS",
            "SPORT_IDS <= 32u",
            "SPORT_POLL_BYTES <= BTL_TX_MAX"
            " && SPORT_ANSWER_MAX < BTL_RX_MAX",
        ),
    },
    "sumd": {
        "shared/outputs/rx_frame_page.c": (
            "RXBUS_RAW_MAX >= SUMD_FRAME_MAX",
        ),
        "shared/outputs/rx_frames.c": (
            "RX_FRAMES_TIMES >= SUMD_FRAME_MAX",
        ),
    },
    "rxuart": {
        "shared/outputs/rx_frames.c": (
            "(unsigned)RXBUS_SBUS == (unsigned)RXU_BUS_SBUS"
            " && (unsigned)RXBUS_SUMD == (unsigned)RXU_BUS_SUMD"
            " && (unsigned)RXBUS_CRSF == (unsigned)RXU_BUS_CRSF"
            " && (unsigned)RXBUS_PPM == (unsigned)RXU_BUS_PPM"
            " && (unsigned)RXBUS_COUNT == (unsigned)RXU_BUS_COUNT",
        ),
        "shared/outputs/rx_port.c": (
            "LINK_RD_BYTES == RXU_BLOCK_BYTES",
            "LINK_RD_COUNT == RXU_BLOCK_REGS",
            "LINK_RX_BUS_PPM == (unsigned)RXU_BUS_PPM"
            " && LINK_RX_BUS_PPM + 1u == (unsigned)RXU_BUS_COUNT",
        ),
    },
    "ppm": {
        "firmware/iomcu/src/outputs_hw.c": (
            "OUT_PPM_MAX_PINS >= OUT_MAX_SLOTS",
            "PPM_MAX_CHANNELS == OUT_RENDER_PPM_MAX",
            "PPM_CHANNEL_MIN_US == OUT_FLOOR_US "
            "&& PPM_CHANNEL_MAX_US == OUT_CEILING_US",
        ),
    },
    "ppmin": {
        "shared/rxbus/rxbus_ppm.c": (
            "PPMIN_CH_MAX <= RXBUS_CH_MAX",
        ),
    },
    "rcnode": {
        # The link's axes and faces are the angle node's own (node_aface.h,
        # acc_cal.h): AXIS and CAL FACE pass straight through.
        "firmware/node/main/sensor/node_ang.c": (
            "RCNODE_AXIS_X == NAF_AXIS_X && RCNODE_AXIS_Y == NAF_AXIS_Y",
            "RCNODE_FACE_XP == (unsigned)ACC_CAL_X_UP"
            " && RCNODE_FACE_ZN == (unsigned)ACC_CAL_Z_DN",
        ),
        "firmware/node/main/sensor/node_ang_rcal.c": (
            "ACC_CAL_FACES == RCNODE_FACES",
        ),
        # The node's battery thresholds are the node core's (ncore_policy.h).
        "firmware/node/main/common/node_policy.c": (
            "RCNODE_BAT_OFF_MV == NCORE_BAT_OFF_MV",
            "RCNODE_BAT_LOW_MV == NCORE_BAT_LOW_MV",
        ),
        # The panel's central keeps INFO whole, takes a packet in one event
        # and writes a control in one write: the rcnode central every role
        # runs on, and the power node's handler on it.
        "shared/node_link/rnode_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_PKT_MAX <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        "shared/ui/wireless/pnode_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_PKT_MAX <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        # A node's own settings come in one event and go in one write.
        "shared/node_link/node_cfg_link.c": (
            "RCNODE_CONFIG_LEN <= BLEU_EVT_DATA",
            "RCNODE_PWR_FRONT_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        # The panel's motor run on the servo node: its BENCH subscription
        # is one of the node's slots and the whole BENCH page fits it.
        "shared/node_link/srv_thr.c": (
            "SRV_THR_SLOT < RCNODE_SUB_SLOTS",
            "LINK_BN_COUNT <= RCNODE_SUB_COUNT_MAX",
            "SRV_THR_SENSE_SLOT < RCNODE_SUB_SLOTS"
            " && SRV_THR_SENSE_SLOT != SRV_THR_SLOT",
        ),
        # The panel's name keyboard holds a node's name and no more.
        "shared/ui/wireless/wireless_pnode.c": (
            "UI_TEXTKEY_NODE_MAX == RCNODE_UNAME_MAX",
        ),
        # The panel's client keeps INFO and STATUS whole, takes a report in
        # one event and a CONTROL write in one write.
        "shared/ui/wireless/bal_ctl.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_BAL_REPORT_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        # The angle node's client alike, with its 20-byte frame.
        "shared/ui/wireless/ang_node.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_ANG_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
        ),
        # The servo node's client alike, with its 26-byte frame.
        "shared/node_link/srv_node.c": (
            "RCNODE_INFO_LEN <= BLEU_PARAM_MAX",
            "RCNODE_STATUS_LEN <= BLEU_EVT_DATA",
            "RCNODE_SRV_LEN <= BLEU_EVT_DATA",
            "RCNODE_CTL_MAX <= BLEU_WRITE_MAX",
            "RCNODE_SRV_PW_LEN <= BLEU_EVT_DATA",
        ),
        # The panel joins the servo node's long packets from its events: a
        # short packet is one event, a long one's length fits a byte.
        "shared/node_link/srv_win.c": (
            "RCNODE_PKT_MAX <= SRV_WIN_SLICE",
            "RCNODE_PKT_LONG <= 255u",
        ),
        # A SRV_TUN is one long write, and the panel waits for a tunnel
        # answer as long as the node waits for one frame's.
        "shared/node_link/srv_tun.c": (
            "RCNODE_TUN_MAX <= BLEU_WRITE_EXT_MAX",
            "SRV_TUN_ANSWER_MS == RCNODE_TUN_ANSWER_MS",
        ),
        # The bench's one state reads the servo node's frame events, ports
        # and rail packet STATE as they are.
        "shared/ui/servo_node/srv_pair.c": (
            "PAIR_EV_STOP == RCNODE_SEV_STOP"
            " && PAIR_EV_KA_LOST == RCNODE_SEV_KA_LOST"
            " && PAIR_EV_BLE_LOST == RCNODE_SEV_BLE_LOST"
            " && PAIR_EV_IOMCU_LOST == RCNODE_SEV_IOMCU_LOST"
            " && PAIR_EV_ARM_FAILED == RCNODE_SEV_ARM_FAILED"
            " && PAIR_EV_ARMED == RCNODE_SEV_ARMED"
            " && PAIR_EV_ASK_END == RCNODE_SEV_ASK_END"
            " && PAIR_EV_STALL == RCNODE_SEV_STALL",
            "PAIR_PW_PORTS == RCNODE_SPT_PORTS",
            "PAIR_PW_STATE_NONE == RCNODE_SPS_NONE",
        ),
        # The servo node's channel stream and writes: its channels are the
        # node's outputs and PASS's, its sources PASS SOURCE's, SETMV's
        # range RAIL_MV's, and the write reasons 1 to 4 the gate's.
        "firmware/node/main/servo_ble/node_srv_win.c": (
            "RCNODE_SRV_CH == NSB_OUTS && RCNODE_SRV_CH == LINK_PA_CHANNELS",
            "(int)RCNODE_SOY_NO_PANEL == (int)NODE_SRV_PW_NO_PANEL"
            " && (int)RCNODE_SOY_STOP == (int)NODE_SRV_PW_STOP"
            " && (int)RCNODE_SOY_NO_IOMCU == (int)NODE_SRV_PW_NO_IOMCU"
            " && (int)RCNODE_SOY_OFF_OWED == (int)NODE_SRV_PW_OFF_OWED",
            "RCNODE_SSRC_OFF == LINK_PA_SRC_OFF"
            " && RCNODE_SSRC_PASS == LINK_PA_SRC_PASS"
            " && RCNODE_SSRC_BENCH == LINK_PA_SRC_BENCH",
            "RCNODE_SMV_MIN == LINK_PW_MV_MIN"
            " && RCNODE_SMV_MAX == LINK_PW_MV_MAX",
        ),
        # The power node's shunt fits INFO's and SHUNT's 16 bits, the
        # smallest shunt runs at ADCRANGE 1 within the INA228 driver's
        # limit, and the first shunt at ADCRANGE 0, 82uOhm, is within it
        # too (rcnode_adcrange()); COARSE's 2000A is the driver's limit.
        "firmware/node/main/screen/node_aface.c": (
            "NAF_LEN_MIN == RCNODE_LEN_MIN_MM"
            " && NAF_LEN_MAX == RCNODE_LEN_MAX_MM",
        ),
        "firmware/node/main/sensor/node_pwr_sens.c": (
            "RCNODE_SHUNT_MAX_UOHM <= UINT16_MAX",
            "(uint64_t)RCNODE_FS_NARROW_NV "
            "<= (uint64_t)INA228_FS_MA_LIMIT * RCNODE_SHUNT_MIN_UOHM",
            "RCNODE_FS_MAX_MA == INA228_FS_MA_LIMIT",
            "RCNODE_FACTOR_ONE == INA228_FACTOR_ONE"
            " && RCNODE_FACTOR_MAX == INA228_FACTOR_MAX",
            "RCNODE_FS_NARROW_NV / RCNODE_SHUNT_MIN_UOHM >= RCNODE_FS_WANT_MA",
            "RCNODE_FS_NARROW_NV "
            "/ (RCNODE_FS_NARROW_NV / RCNODE_FS_WANT_MA + 1u) "
            "< RCNODE_FS_WANT_MA",
            "(uint64_t)RCNODE_FS_WIDE_NV "
            "<= (uint64_t)INA228_FS_MA_LIMIT "
            "* (RCNODE_FS_NARROW_NV / RCNODE_FS_WANT_MA + 1u)",
        ),
        # The servo frame's panel and arm fields and its events are the
        # node's policy's values (node_srv_policy.h).
        "firmware/node/main/servo_ble/node_srv_frame.c": (
            "(int)NODE_SRV_LINKED == (int)RCNODE_SRV_LINKED"
            " && (int)NODE_SRV_PANEL_LOST == (int)RCNODE_SRV_LOST"
            " && (int)NODE_SRV_STOPPED == (int)RCNODE_SRV_STOPPED",
            "(int)NODE_SRV_ARM_WAIT == (int)RCNODE_SRV_ARM_WAIT"
            " && (int)NODE_SRV_ARMED == (int)RCNODE_SRV_ARMED",
            "(int)NODE_SRV_ARM_OK == (int)RCNODE_ARMWHY_NONE"
            " && (int)NODE_SRV_ARM_NO_PANEL == (int)RCNODE_ARMWHY_NO_PANEL"
            " && (int)NODE_SRV_ARM_STOP == (int)RCNODE_ARMWHY_STOP"
            " && (int)NODE_SRV_ARM_NO_IOMCU == (int)RCNODE_ARMWHY_NO_IOMCU"
            " && (int)NODE_SRV_ARM_ROLES == (int)RCNODE_ARMWHY_ROLES"
            " && (int)NODE_SRV_ARM_OFF_OWED == (int)RCNODE_ARMWHY_OFF_OWED"
            " && (int)NODE_SRV_ARM_BUSY == (int)RCNODE_ARMWHY_BUSY"
            " && (int)NODE_SRV_ARM_WAIT_OUT == (int)RCNODE_ARMWHY_WAIT"
            " && (int)NODE_SRV_ARM_NACK == (int)RCNODE_ARMWHY_NACK"
            " && (int)NODE_SRV_ARM_NO_GRANT == (int)RCNODE_ARMWHY_GRANT"
            " && (int)NODE_SRV_ARM_NO_GRANT == (int)RCNODE_ARMWHY_MAX",
            "NODE_SRV_EV_STOP == RCNODE_SEV_STOP"
            " && NODE_SRV_EV_KA_LOST == RCNODE_SEV_KA_LOST"
            " && NODE_SRV_EV_BLE_LOST == RCNODE_SEV_BLE_LOST"
            " && NODE_SRV_EV_IOMCU_LOST == RCNODE_SEV_IOMCU_LOST"
            " && NODE_SRV_EV_ARM_FAILED == RCNODE_SEV_ARM_FAILED"
            " && NODE_SRV_EV_ARMED == RCNODE_SEV_ARMED",
            "((NODE_SRV_EV_STOP | NODE_SRV_EV_KA_LOST | NODE_SRV_EV_BLE_LOST"
            " | NODE_SRV_EV_IOMCU_LOST | NODE_SRV_EV_ARM_FAILED"
            " | NODE_SRV_EV_ARMED) & RCNODE_SEV_ASK_END) == 0",
            "NODE_SRV_EV_STALL == RCNODE_SEV_STALL"
            " && (NODE_SRV_EV_STALL & RCNODE_SEV_ASK_END) == 0",
            # The rail packet: SRV_POWER's targets, the switch's ends and
            # the policy's reasons, and board 4's last STATE.
            "NODE_SRV_PW_RAIL == RCNODE_SPT_RAIL"
            " && LINK_PW_PORT_ALL == RCNODE_SPT_PORTS",
            "(int)NODE_SRV_PWR_TAKEN == (int)RCNODE_SPW_TAKEN"
            " && (int)NODE_SRV_PWR_REFUSED == (int)RCNODE_SPW_REFUSED"
            " && (int)NODE_SRV_PWR_NACK == (int)RCNODE_SPW_NACK"
            " && (int)NODE_SRV_PWR_NO_ANSWER == (int)RCNODE_SPW_NO_ANSWER"
            " && (int)NODE_SRV_PWR_TIMEOUT == (int)RCNODE_SPW_TIMEOUT"
            " && (int)NODE_SRV_PWR_SUPPLY_OFF == (int)RCNODE_SPW_SUPPLY_OFF"
            " && (int)NODE_SRV_PWR_PORTS_OFF == (int)RCNODE_SPW_PORTS_OFF"
            " && (int)NODE_SRV_PWR_ALL_OFF == (int)RCNODE_SPW_ALL_OFF",
            "(int)NODE_SRV_PW_OK == (int)RCNODE_SPY_OK"
            " && (int)NODE_SRV_PW_NO_PANEL == (int)RCNODE_SPY_NO_PANEL"
            " && (int)NODE_SRV_PW_STOP == (int)RCNODE_SPY_STOP"
            " && (int)NODE_SRV_PW_NO_IOMCU == (int)RCNODE_SPY_NO_IOMCU"
            " && (int)NODE_SRV_PW_OFF_OWED == (int)RCNODE_SPY_OFF_OWED"
            " && (int)NODE_SRV_PW_NO_SUPPLY == (int)RCNODE_SPY_NO_SUPPLY"
            " && (int)NODE_SRV_PW_SUPPLY_UNSET == (int)RCNODE_SPY_SUPPLY_UNSET"
            " && (int)NODE_SRV_PW_ON_BUSY == (int)RCNODE_SPY_ON_BUSY"
            " && (int)NODE_SRV_PW_GRANT == (int)RCNODE_SPY_GRANT",
            "LINK_PW_STATE_FAULT == RCNODE_SPS_MAX",
        ),
        # The balance report's flags are shared/vibe's, bit for bit.
        "firmware/node/main/sensor/node_bal.c": (
            "RCNODE_BF_VALID == VIBE_F_VALID",
            "RCNODE_BF_INDEX_SEEN == VIBE_F_INDEX_SEEN",
            "RCNODE_BF_INDEX_STEADY == VIBE_F_INDEX_STEADY",
            "RCNODE_BF_INDEX_LOST == VIBE_F_INDEX_LOST",
            "RCNODE_BF_NO_INDEX == VIBE_F_NO_INDEX",
            "RCNODE_BF_CLIPPED == VIBE_F_CLIPPED",
            "RCNODE_BF_DC_OK == VIBE_F_DC_OK",
            "RCNODE_BF_BLADE_OK == VIBE_F_BLADE_OK",
            "RCNODE_BF_QUALITY == VIBE_F_QUALITY",
            "RCNODE_BF_EDGE_DROPPED == VIBE_F_EDGE_DROPPED",
            "RCNODE_BF_RPM_RANGE == VIBE_F_RPM_RANGE",
            "RCNODE_BF_RESTARTED == VIBE_F_RESTARTED",
            "RCNODE_BF_AMBIG == VIBE_F_AMBIG",
            "RCNODE_BLADES_MAX == VIBE_BLADES_MAX",
            "(BAL_VIBE_FLAGS & RCNODE_BF_COUNTS) == 0u",
        ),
    },
    "prnengine": {
        # The printer's central writes a command in one long write; a
        # file's edges are the bitmap's and its longest line fits the
        # bitmap's.
        "shared/label/print_ctl.c": (
            "PRN_CMD_MAX <= BLEU_WRITE_EXT_MAX",
        ),
        "shared/label/print_spec.c": (
            "(int)LABEL_EDGE_TOP == (int)PRN_EDGE_TOP "
            "&& (int)LABEL_EDGE_BOTTOM == (int)PRN_EDGE_BOTTOM "
            "&& (int)LABEL_EDGE_LEFT == (int)PRN_EDGE_LEFT "
            "&& (int)LABEL_EDGE_RIGHT == (int)PRN_EDGE_RIGHT",
            "PRN_LINE_BYTES <= LABEL_LINE_BYTES_MAX",
        ),
    },
    "witmotion": {
        "shared/ui/wireless/imu_ble.c": (
            "WIT_CMD_LEN <= BLEU_WRITE_MAX",
        ),
    },
}
