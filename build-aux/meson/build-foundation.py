#!/usr/bin/env python3

import argparse
import glob
import os
import shlex
import shutil
import stat
import subprocess
import sys

parser = argparse.ArgumentParser(description='Build a Foundation package as one relocatable object')
parser.add_argument('--compiler', required=True)
parser.add_argument('--package', required=True)
parser.add_argument('--work', required=True)
parser.add_argument('--object', required=True)
parser.add_argument('--header', required=True)
parser.add_argument('--ar', default='ar')
parser.add_argument('cc', nargs='+')
args = parser.parse_args()

work = os.path.abspath(args.work)
bundle = os.path.join(work, 'bundle')
shutil.rmtree(bundle, ignore_errors=True)
os.makedirs(work, exist_ok=True)

wrapper = os.path.join(work, 'cc')
with open(wrapper, 'w', encoding='utf-8') as script:
    script.write('#!/bin/sh\nexec %s -fvisibility=hidden "$@"\n' % ' '.join(shlex.quote(part) for part in args.cc))
os.chmod(wrapper, os.stat(wrapper).st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)

env = dict(os.environ)
env['FOUNDATION_C_COMPILER'] = wrapper
env['FOUNDATION_ARCHIVER'] = args.ar
env['HOME'] = os.path.join(work, 'home')
env['FOUNDATION_BUILD_CACHE'] = os.path.join(work, 'cache')
env.setdefault('TMPDIR', work)

result = subprocess.run([args.compiler, 'build-library', os.path.abspath(args.package),
                         '-o', bundle, '--kind', 'static', '--pic', '--backend', 'c'],
                        env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
if result.returncode != 0:
    sys.stderr.write(result.stdout)
    sys.exit(result.returncode)

archives = glob.glob(os.path.join(bundle, 'lib', '*.a'))
headers = [path for path in glob.glob(os.path.join(bundle, 'include', '*.h'))]
if len(archives) != 1 or len(headers) != 1:
    sys.stderr.write('expected one archive and one header in %s\n' % bundle)
    sys.exit(1)
linked = subprocess.run(args.cc + ['-r', '-nostdlib', '-Wl,--whole-archive', archives[0],
                         '-Wl,--no-whole-archive', '-o', args.object])
if linked.returncode != 0:
    sys.exit(linked.returncode)
shutil.copyfile(headers[0], args.header)
library = os.path.join(bundle, 'include', 'foundation', 'library.h')
target = os.path.join(os.path.dirname(args.header), 'foundation')
os.makedirs(target, exist_ok=True)
shutil.copyfile(library, os.path.join(target, 'library.h'))
