# Spinel on ESP-IDF: its runtime (libspinel_rt's members) compiled from
# the Spinel checkout at $SPINEL_DIR for the ESP-IDF target, and the Ruby
# VMs that run programs on it. Nothing in that checkout is changed: what
# ESP-IDF lacks comes from Spinel's lib/newlib headers (a newlib or
# picolibc board's), and what is ESP-IDF's own from port/ ahead of them
# (headers, and the stand-in functions in port/sp_esp.c).
#
# Its C, by how it is linked:
# - once for the whole firmware, the component itself: port/ and vms.c
#   (the table of VMs, include/espinel_vm.h)
# - into each VM's object (main/CMakeLists.txt's espinel_add_vm): vm/vm.c
#   (espinel_vm_entry), Spinel's packages' C (espinel_vm_support) and the
#   runtime (espinel_rt)
set(SPINEL_DIR $ENV{SPINEL_DIR})
if(NOT SPINEL_DIR)
  message(FATAL_ERROR "SPINEL_DIR is not set (the Docker image sets it)")
endif()
set(SPINEL_LIB ${SPINEL_DIR}/lib)
# Searched in this order before the toolchain's headers, each of which
# reads the next one's (#include_next)
set(SPINEL_PORT_INCLUDES port ${SPINEL_LIB}/newlib)

# RT_MEMBERS and RE_SRC of Spinel's Makefile
set(SPINEL_RT_MEMBERS
  sp_bigint sp_crypto sp_pack sp_time sp_core sp_net sp_system sp_gc sp_slab
  sp_alloc sp_dtoa sp_marshal sp_format sp_format_nf sp_string sp_inspect
  sp_poly_cold sp_array sp_str sp_str_cold sp_str_crypt sp_hash sp_proc sp_exc
  sp_re sp_random sp_fiber sp_sched sp_io sp_iobuffer sp_cold sp_enum_str
  sp_process sp_process_status sp_rtclass sp_dsend sp_core_methods)
set(SPINEL_RE_SRCS re_compile re_exec re_utf8 unicase re_spinel)

# The runtime, built into an archive of its own that the app does not link:
# every Ruby VM takes the members it needs from it into an object of its own
# (main/CMakeLists.txt), so each VM has its own copy of Spinel's globals.
set(rt_srcs)
foreach(m ${SPINEL_RT_MEMBERS})
  list(APPEND rt_srcs ${SPINEL_LIB}/${m}.c)
endforeach()
foreach(m ${SPINEL_RE_SRCS})
  list(APPEND rt_srcs ${SPINEL_LIB}/regexp/${m}.c)
endforeach()

# The component itself is what stands in for the C library (one for the
# whole process, shared by every VM), and the table of VMs. WHOLE_ARCHIVE:
# its poll replaces ESP-IDF's.
idf_component_register(SRCS port/sp_esp.c vms.c
                       INCLUDE_DIRS ${SPINEL_PORT_INCLUDES} include ${SPINEL_LIB}
                       PRIV_INCLUDE_DIRS ${SPINEL_LIB}/regexp ${SPINEL_LIB}/regexp/shim
                       REQUIRES pthread lwip esp_hw_support heap esp_timer vfs
                       WHOLE_ARCHIVE)

# What Spinel's Makefile gives the runtime (COPT, SEC_FLAGS) and the
# generated program, for both halves of the program to agree.
set(SPINEL_DEFS -DSP_ONE_STRING -ffp-contract=off -include sp_esp_config.h)
target_compile_options(${COMPONENT_LIB} PUBLIC ${SPINEL_DEFS})
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-all -w)

# picolibc's fflush(NULL) dereferences the NULL instead of flushing every
# stream; sp_esp.c's __wrap_fflush takes it (every VM's runtime calls it).
if(CONFIG_LIBC_PICOLIBC)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=fflush")
endif()

if(CMAKE_BUILD_EARLY_EXPANSION)
  return()
endif()

add_library(espinel_rt STATIC ${rt_srcs})
target_link_libraries(espinel_rt PRIVATE ${COMPONENT_LIB})
# port/ and lib/newlib ahead of every other component's headers, as for the component
target_include_directories(espinel_rt BEFORE PRIVATE ${SPINEL_PORT_INCLUDES} include ${SPINEL_LIB}
                           ${SPINEL_LIB}/regexp ${SPINEL_LIB}/regexp/shim)
# -Os, not Spinel's -O2: the runtime is most of a program's flash, and with
# -O2 one with TLS (examples/aws_iot) outgrows the 1.5 MB app partition.
# The generated C, the program's own code, keeps -O2.
target_compile_options(espinel_rt PRIVATE -Os -Wno-all -w)

# What each VM takes its own copy of besides the runtime, as the archive
# members it needs: C that calls the runtime (Spinel's bundled packages)
set(SPINEL_PACKAGES ${SPINEL_DIR}/packages)
set(SPINEL_PACKAGE_C_SRCS
  ${SPINEL_PACKAGES}/json/sp_json.c
  ${SPINEL_PACKAGES}/stringio/sp_stringio.c
  ${SPINEL_PACKAGES}/strscan/sp_strscan.c
  ${SPINEL_PACKAGES}/base64/sp_base64.c)
add_library(espinel_vm_support STATIC ${SPINEL_PACKAGE_C_SRCS})
target_link_libraries(espinel_vm_support PRIVATE ${COMPONENT_LIB})
target_include_directories(espinel_vm_support PRIVATE ${SPINEL_PACKAGES}/json ${SPINEL_PACKAGES}/stringio)
set_source_files_properties(${SPINEL_PACKAGE_C_SRCS} PROPERTIES COMPILE_OPTIONS "-O2;-w")

# The VM's own side, compiled into every VM's object whole, as it defines
# malloc, exit and atexit for the VM, which no archive lookup would pull
# in: espinel_add_vm links this, and each VM compiles the source with its
# own ESPINEL_VM_RUN. It reads and sets Spinel's globals (the GC's budget),
# so it goes with them. Never in the component's SRCS: there it would take
# malloc and exit over for the whole firmware.
add_library(espinel_vm_entry INTERFACE)
target_sources(espinel_vm_entry INTERFACE ${CMAKE_CURRENT_LIST_DIR}/vm/vm.c)
target_link_libraries(espinel_vm_entry INTERFACE ${COMPONENT_LIB} idf::freertos idf::esp_hw_support)
