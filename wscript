#
# This file is the default set of rules to compile a Pebble application.
#
# Feel free to customize this to your needs.
#
# SPDX-FileCopyrightText: 2024 Google LLC
# SPDX-FileCopyrightText: 2026 theRealSquidLover
# SPDX-License-Identifier: Apache-2.0
#
# Changed for DockView in 2026: also compiles common/, bundles one plain
# JavaScript file, and adds the licence texts to the .pbw.
#
import os
import zipfile

# The fonts and SDK code inside the .pbw must be passed on with their licences.
LICENCE_FILES = [
    'LICENSE',
    'NOTICE.md',
    'LICENSES/Apache-2.0.txt',
    'resources/fonts/Inconsolata-LICENSE.txt',
    'resources/fonts/NotoSerif-LICENSE.txt',
]

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    """
    This method is used to configure your build. ctx.load(`pebble_sdk`) automatically configures
    a build for each valid platform in `targetPlatforms`. Platform-specific configuration: add your
    change after calling ctx.load('pebble_sdk') and make sure to set the correct environment first.
    Universal configuration: add your change prior to calling ctx.load('pebble_sdk').
    """
    ctx.load('pebble_sdk')


def add_licences(ctx):
    bundle = ctx.bldnode.find_node(ctx.env.BUNDLE_NAME).abspath()
    wanted = {name: ctx.path.find_node(name).read('rb') for name in LICENCE_FILES}
    with zipfile.ZipFile(bundle, 'r') as pbw:
        present = {name: pbw.read(name) for name in LICENCE_FILES if name in pbw.namelist()}
        if present == wanted:
            return
        stale = any(name in present for name in LICENCE_FILES)
    if not stale:
        with zipfile.ZipFile(bundle, 'a', zipfile.ZIP_DEFLATED) as pbw:
            for name, data in wanted.items():
                pbw.writestr(name, data)
        return
    tmp = bundle + '.tmp'
    with zipfile.ZipFile(bundle, 'r') as src, zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as dst:
        for info in src.infolist():
            if info.filename not in wanted:
                dst.writestr(info, src.read(info.filename))
        for name, data in wanted.items():
            dst.writestr(name, data)
    os.replace(tmp, bundle)


def build(ctx):
    ctx.load('pebble_sdk')
    ctx.add_post_fun(add_licences)

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob(['src/c/**/*.c', 'common/**/*.c']), target=app_elf, bin_type='app')

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': platform, 'app_elf': app_elf, 'worker_elf': worker_elf})
            ctx.pbl_build(source=ctx.path.ant_glob(['worker_src/c/**/*.c', 'common/**/*.c']),
                          target=worker_elf,
                          bin_type='worker')
        else:
            binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env

    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob('src/js/pebble-js-app.js'))
