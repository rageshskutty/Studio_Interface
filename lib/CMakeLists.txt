# Portable library: built as an ESP-IDF component on target, as a plain static
# library for host tests, the PC client and the plugin.
set(P4_LIB_SRCS
    p4n/p4n.c p4n/jitbuf.c
    dsp/chain.c dsp/biquad.c dsp/mod_filters.c dsp/mod_dynamics.c
    dsp/mod_dyneq.c dsp/mod_sat.c dsp/mod_fdn.c
    mixer/mixer.c)
set(P4_LIB_INCS p4n dsp mixer)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${P4_LIB_SRCS} INCLUDE_DIRS ${P4_LIB_INCS})
    target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -ffast-math)
else()
    add_library(p4lib STATIC ${P4_LIB_SRCS})
    target_include_directories(p4lib PUBLIC ${P4_LIB_INCS})
    set_target_properties(p4lib PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    if(NOT MSVC)
        target_compile_options(p4lib PRIVATE -Wall -Wextra -Wno-unused-parameter)
        target_link_libraries(p4lib PUBLIC m)
    endif()
endif()
