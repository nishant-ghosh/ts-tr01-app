include_directories (
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${DIR_API}
)

add_executable(${TARGET}
    main.c
    cfg.c
    cmd_l3.c
    iconfig.c
    mcounter.c
    pairing_key.c
    ts_l2.c
    ts_l3.c
    secchnl.c
    session.c
    sleep.c
    tls.c
    kdb_config.c
)
