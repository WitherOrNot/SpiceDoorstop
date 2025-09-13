project('SpiceDoorstop', 'c',
        default_options: ['c_std=c11', 'warning_level=2'])

add_global_arguments(
    '-DWIN32_LEAN_AND_MEAN',
    language: ['c'])

if meson.get_compiler('c').get_id() == 'gcc'
    add_global_arguments(
        '-Wno-pointer-arith',
        '-Wno-address',
        '-Wno-cast-function-type',
        '-Wno-unused-parameter',
        '-Wno-unused-but-set-parameter',
        '-Wno-attributes',
        '-Wno-unknown-pragmas',
        language: ['c'])
    add_global_link_arguments('-static', language: ['c'])
    if get_option('buildtype') == 'release'
        add_global_arguments(
            '-fno-ident',
            '-ffunction-sections',
            '-fdata-sections',
            '-fvisibility=hidden',
            '-fno-omit-frame-pointer',
            '-O2',
            '-pipe',
            language: ['c'])
        add_global_link_arguments(
            '-s',
            '-Wl,--gc-sections',
            language: ['c'])
    elif get_option('buildtype') == 'debug'
        add_global_arguments(
            '-gdwarf',
            '-g3',
            '-fno-omit-frame-pointer',
            '-Og',
            '-pipe',
            language: ['c'])
        add_global_arguments(
            '-D_DEBUG',
            language: ['c'])
    endif
endif

subdir('src')
