# SPDX-License-Identifier: MIT
# These libnosys stubs warn at link time. --defsym binds each name to
# cross_probe_stub.cpp's stub without a C++ declaration of a C library name.
# GNU ld documents binding a symbol to an existing symbol's address:
# https://sourceware.org/binutils/docs-2.45/ld/Options.html (--defsym).
# Calls through a bound function name are UNCONFIRMED; probes never run.
# _sbrk and _exit stay with nosys.
set(EMB_UTIL_PROBE_SYSCALLS _chown _close _execve _fork _fstat _getentropy
    _getpid _gettimeofday _isatty _kill _link _lseek _open _read _readlink _stat
    _symlink _times _unlink _wait _write)

# A freestanding cross-compiled image that exists to be measured and to prove
# the headers stand alone. Nothing runs it. Its sources are owned, so the strict
# target's warnings are errors here. No exceptions and no RTTI, and the nosys
# specs, make the link fail on any symbol that newlib and libnosys do not define,
# such as an SDK, RTOS or thread function.
function(emb_util_add_cross_probe NAME)
    cmake_parse_arguments(PROBE "" "SOURCE" "LIBRARIES" ${ARGN})
    if(NOT PROBE_SOURCE OR PROBE_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "emb_util_add_cross_probe(${NAME}): SOURCE is "
            "required and nothing else is accepted but LIBRARIES")
    endif()
    add_executable(${NAME} ${PROBE_SOURCE} cross_probe_stub.cpp)
    set_target_properties(${NAME} PROPERTIES SUFFIX ".elf")
    target_compile_features(${NAME} PRIVATE cxx_std_20)
    target_link_libraries(${NAME} PRIVATE emb_util_strict ${PROBE_LIBRARIES})
    target_compile_options(${NAME} PRIVATE -fno-exceptions -fno-rtti)
    target_link_options(${NAME} PRIVATE --specs=nosys.specs)
    foreach(syscall IN LISTS EMB_UTIL_PROBE_SYSCALLS)
        target_link_options(${NAME} PRIVATE
            LINKER:--defsym=${syscall}=emb_util_probe_unsupported)
    endforeach()
endfunction()

# The freestanding probe checks linking and supplies the footprint image (AR-2).
emb_util_add_cross_probe(emb_util_header_probe
    SOURCE header_probe.cpp
    LIBRARIES emb_util::core
)

# The umbrella excludes the harness, so this probe checks it separately (AR-2).
emb_util_add_cross_probe(emb_util_testing_probe
    SOURCE testing_probe.cpp
    LIBRARIES emb_util::testing
)

# The usage examples marked for firmware compile here, against the strict
# target, because they use freestanding code. tests/docs builds the rest.
house_cxx_add_doc_examples(emb_util_firmware_doc_examples PACKAGE emb_util
    GROUP firmware GROUPS firmware
    DOCUMENTS ${PROJECT_SOURCE_DIR}/docs/usage-guide.md
    HARNESS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/docs
    LIBRARIES emb_util::core)
