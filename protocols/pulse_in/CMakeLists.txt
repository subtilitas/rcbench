# The pulse input: the rising edges of an rpm sensor on one pin, turned into
# a frequency and an rpm.  pulse_in.c reads the words the capture leaves in
# its DMA (direct memory access) ring and measures over a window of whole
# turns.  Pure C with no include outside this folder and the C standard
# headers; rp2350/ holds the PIO (programmable input/output) capture.
set(SRCS pulse_in.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_pulse_in STATIC ${SRCS})
    target_include_directories(rcbench_pulse_in PUBLIC include)
    # The pin driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
