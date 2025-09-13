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
