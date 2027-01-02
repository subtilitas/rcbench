# The telemetry line: one half-duplex wire on one pin that sends the
# characters of a poll, lets the wire go and receives the answer.  btl_form.c
# holds the line formats, the clock divider, the stream the PIO
# (programmable input/output) program sends and the words it receives.  Pure
# C with no include outside this folder and the C standard headers; rp2350/
# holds the pin driver.
set(SRCS btl_form.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_btline STATIC ${SRCS})
    target_include_directories(rcbench_btline PUBLIC include)
    # The pin driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
