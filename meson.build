project(
    'mdutils',
    'c',
    version: run_command(
        'sh',
        '-c', 'v=$(git describe --tags --always --dirty 2>/dev/null || true); v=${v#v}; [ -n "$v" ] && printf "%s" "$v" || printf "0.0.0"',
        check: false,
    ).stdout().strip(),
    license: 'AGPL-3.0-or-later',
    default_options: [
        'c_std=c99',
        'warning_level=2',
    ],
)
project_author = 'Lenik'
project_email = 'mdutils@bodz.net'
project_year = 2026

fs = import('fs')
c = meson.get_compiler('c')

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
pkgdatadir = datadir / meson.project_name()
pkgdocdir = datadir / 'doc' / meson.project_name()

config_h = configuration_data()
config_h.set_quoted('PROJECT_VERSION', meson.project_version())
config_h.set_quoted('PROJECT_AUTHOR', project_author)
config_h.set_quoted('PROJECT_EMAIL', project_email)
config_h.set('PROJECT_YEAR', project_year)

config_h.set_quoted('PREFIX', prefix)
config_h.set_quoted('DATADIR', datadir)
config_h.set_quoted('MANDIR', mandir)
config_h.set_quoted('PKGDATADIR', pkgdatadir)
config_h.set_quoted('LOCALEDIR', localedir)

configure_file(
    output: 'config.h',
    configuration: config_h,
)

bas_c_dep = dependency('bas-c', required: true)
# bas_cpp_dep = dependency('bas-cpp', required: true)

# bas_c_static_dep = dependency('bas-c-static', required: true)
# bas_cpp_static_dep = dependency('bas-cpp-static', required: true)

objects = []

# Build assets.zip every time (no file dependency)
assets_dir = meson.current_source_dir() / 'assets'
assets_src = 'src/assets.s'
if fs.exists(assets_dir) and fs.exists(assets_src)
    build_dir = meson.current_build_dir()
    assets_zip = custom_target(
        'assets_zip',
        output: 'assets.zip',
        input: [],
        command: [
            'sh',
            '-c', 'dst=$(readlink -f "@1@"); cd "@0@" && zip -r "$dst" .'.format(assets_dir, '@OUTPUT@'),
        ],
        #build_always : true,
        build_by_default: true,
        install: false,
    )

    # Compile assembly file that embeds assets.zip using .incbin
    # Use configure_file to copy assets.s to build directory
    assets_s = configure_file(
        input: 'src/assets.s',
        output: 'assets.s',
        copy: true,
    )

    # Compile the assembly file (assets.zip will be in the same directory)
    as = find_program('as', required: true)
    assets_o = custom_target(
        'assets_o',
        output: 'assets.o',
        input: [assets_s, assets_zip],
        command: [as, '-o', '@OUTPUT@', '@INPUT0@'],
        depends: assets_zip,
    )

    objects += [assets_o]
endif

# Disable all warnings (wx 3.0 and deps are noisy)
nowarn = c.get_supported_arguments(['-w', '/w'])
bas_args = ['-DLOGGER_NAME=mdutils', '-DASSETS_NAME=mdutils']

c_pch = 'src/c_pch.h'
c_args = [nowarn, bas_args, '-DTEXT_DOMAIN=mdutils']

exe_inc = [
    include_directories('src'),
]

exe_deps = [
    bas_c_dep,
]

subdir('po')

sources = [
    'src/util/files.c',
    'src/util/markdown.c',
    'src/util/strings.c',
]

lib_mdutils_static = static_library(
    'mdutils',
    sources,
    objects,
    c_args: c_args,
    c_pch: c_pch,
    include_directories: exe_inc,
    dependencies: exe_deps,
)

executable(
    'md-reindex',
    'src/md-reindex.c',
    c_args: c_args,
    c_pch: c_pch,
    include_directories: exe_inc,
    dependencies: exe_deps,
    link_with: lib_mdutils_static,
    install: true,
    install_dir: bindir,
)

install_data(
    'md-reindex.bash',
    install_dir: datadir / 'bash-completion' / 'completions',
    rename: 'md-reindex',
)

install_data(
    [
        'LICENSE',
        'README.md',
        'README-zh.md',
    ],
    install_dir: pkgdocdir,
)

config_man = configuration_data()
config_man.set('PROJECT_VERSION', meson.project_version())
config_man.set('PROJECT_AUTHOR', project_author)
config_man.set('PROJECT_EMAIL', project_email)
config_man.set('PROJECT_YEAR', project_year)

configure_file(
    input: 'md-reindex.1.in',
    output: 'md-reindex.1',
    configuration: config_man,
    install: true,
    install_dir: mandir / 'man1',
)

# look task: list what installed files looks like
# ninja install <tmpdir> && tree <tmpdir> && rm -fr <tmpdir>
run_target(
    'look',
    command: [
        'bash',
        '-euc', '''
            tmpdir=$(mktemp -d)
            DESTDIR=$tmpdir meson install -C "@BUILD_ROOT@"
            tree "$tmpdir"
            rm -fr "$tmpdir"
        ''',
    ],
)

# Fast local debugging against the active installation prefix:
# symlink installed paths to project/build outputs.
run_target(
    'install-symlinks',
    command: [
        'bash',
        '-euc', '''
            prefix="@0@"
            bindir="@1@"
            compdir="@2@/bash-completion/completions"
            man1dir="@3@/man1"
            localedir="@4@"

            mkdir -p "$bindir" "$compdir" "$man1dir"

            sudo ln -sfn "@BUILD_ROOT@/md-reindex" "$bindir/md-reindex"
            sudo ln -sfn "@BUILD_ROOT@/md-reindex.1" "$man1dir/md-reindex.1"
            sudo ln -sfn "@SOURCE_ROOT@/md-reindex.bash" "$compdir/md-reindex"

            while IFS= read -r lang; do
                [ -n "$lang" ] || continue
                dst_dir="$localedir/$lang/LC_MESSAGES"
                src_mo="@BUILD_ROOT@/po/$lang/LC_MESSAGES/mdutils.mo"
                if [ -e "$src_mo" ]; then
                    sudo mkdir -p "$dst_dir"
                    sudo ln -sfn "$src_mo" "$dst_dir/mdutils.mo"
                fi
            done < "@SOURCE_ROOT@/po/LINGUAS"

            printf "Symlinks installed under %s\n" "$prefix"
        '''.format(
            get_option('prefix'), #
            bindir,
            datadir,
            mandir,
            localedir,
        ),
    ],
)

run_target(
    'uninstall-symlinks',
    command: [
        'bash',
        '-euc', '''
            prefix="@0@"
            bindir="@1@"
            compdir="@2@/bash-completion/completions"
            man1dir="@3@/man1"
            localedir="@4@"

            for p in \
                "$bindir/md-reindex" \
                "$man1dir/md-reindex.1" \
                "$compdir/md-reindex"
            do
                if [ -L "$p" ]; then
                    sudo rm -f "$p"
                    printf "Removed %s\n" "$p"
                else
                    printf "Skipped (not a symlink): %s\n" "$p"
                fi
            done

            while IFS= read -r lang; do
                [ -n "$lang" ] || continue
                p="$localedir/$lang/LC_MESSAGES/mdutils.mo"
                if [ -L "$p" ]; then
                    sudo rm -f "$p"
                    printf "Removed %s\n" "$p"
                else
                    printf "Skipped (not a symlink): %s\n" "$p"
                fi
            done < "@SOURCE_ROOT@/po/LINGUAS"
        '''.format(
            get_option('prefix'), #
            bindir,
            datadir,
            mandir,
            localedir,
        ),
    ],
)

subdir('tests')