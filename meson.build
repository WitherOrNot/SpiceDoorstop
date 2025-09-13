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

cc = meson.get_compiler('c')
pathcch_lib = cc.find_library('pathcch')

minhook = subproject('minhook')
minhook_dep = minhook.get_variable('minhook_dep')

shared_library(
    'doorstop',
    name_prefix: '',
    vs_module_defs: 'doorstop.def',
    sources: [
        'doorstop.c',
        'execexe.c',
        'avs.c',
        'config.c',
        'hook.c',
        'util.c',
        'iat.c',
        'dirhook.c',
        'avspatch.c'
    ],
    dependencies: [
        pathcch_lib,
        minhook_dep
    ]
)
