/**
 * @file nc_console.c
 * @brief The node core's USB console (nc_console.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_console.h"

/** @brief The REPL; NULL until nc_console_begin() made it. */
static esp_console_repl_t *s_repl;

bool nc_console_begin(const char *prompt, nc_console_dev_t dev)
{
    esp_console_repl_config_t rc = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    esp_err_t e;
    rc.prompt = prompt;
    if (dev == NC_CONSOLE_USB_JTAG) {
        esp_console_dev_usb_serial_jtag_config_t hw =
            ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
        e = esp_console_new_repl_usb_serial_jtag(&hw, &rc, &s_repl);
    } else {
        e = esp_console_new_repl_stdio(&rc, &s_repl);
    }
    if (e != ESP_OK) {
        s_repl = NULL;
        return false;
    }
    return true;
}

void nc_console_add(const esp_console_cmd_t *cmds, size_t n)
{
    for (size_t k = 0; k < n; ++k) {
        (void)esp_console_cmd_register(&cmds[k]);
    }
}

void nc_console_run(void)
{
    if (s_repl == NULL) {
        return;
    }
    (void)esp_console_register_help_command();
    (void)esp_console_start_repl(s_repl);
}
