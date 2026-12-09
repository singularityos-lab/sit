#!/usr/bin/env python3

import argparse
import glob
import hashlib
import os
import shlex
import shutil
import stat
import subprocess
import sys

parser = argparse.ArgumentParser(description='Build Foundation packages as one relocatable object')
parser.add_argument('--compiler', required=True)
parser.add_argument('--package', action='append', required=True)
parser.add_argument('--work', required=True)
parser.add_argument('--object', required=True)
parser.add_argument('--header', action='append', required=True)
parser.add_argument('--ar', default='ar')
parser.add_argument('cc', nargs='+')
args = parser.parse_args()

if len(args.package) != len(args.header):
    sys.exit('every package needs one header')

work = os.path.abspath(args.work)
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


def digest(path):
    with open(path, 'rb') as source:
        return hashlib.sha256(source.read()).hexdigest()


packages = []
runtime = None
for index, package in enumerate(args.package):
    bundle = os.path.join(work, 'bundle-%d' % index)
    members = os.path.join(work, 'members-%d' % index)
    shutil.rmtree(bundle, ignore_errors=True)
    shutil.rmtree(members, ignore_errors=True)
    os.makedirs(members)

    result = subprocess.run([args.compiler, 'build-library', os.path.abspath(package),
                             '-o', bundle, '--kind', 'static', '--pic', '--backend', 'c'],
                            env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout)
        sys.exit(result.returncode)

    archives = glob.glob(os.path.join(bundle, 'lib', '*.a'))
    headers = glob.glob(os.path.join(bundle, 'include', '*.h'))
    if len(archives) != 1 or len(headers) != 1:
        sys.exit('expected one archive and one header in %s' % bundle)

    if subprocess.run([args.ar, 'x', os.path.abspath(archives[0])], cwd=members).returncode != 0:
        sys.exit('cannot unpack %s' % archives[0])
    code = os.path.join(members, 'foundation.o')
    if not os.path.isfile(code):
        sys.exit('no package object in %s' % archives[0])
    packages.append(code)

    support = {os.path.basename(path): digest(path)
               for path in glob.glob(os.path.join(members, '*.o')) if path != code}
    if runtime is None:
        runtime = (members, support)
    elif support != runtime[1]:
        sys.exit('%s was built against a different Foundation runtime' % package)

    shutil.copyfile(headers[0], args.header[index])
    library = os.path.join(bundle, 'include', 'foundation', 'library.h')
    target = os.path.join(os.path.dirname(args.header[index]), 'foundation')
    os.makedirs(target, exist_ok=True)
    shutil.copyfile(library, os.path.join(target, 'library.h'))

support = [os.path.join(runtime[0], name) for name in sorted(runtime[1])]
linked = subprocess.run(args.cc + ['-r', '-nostdlib', '-o', args.object] + packages + support)
sys.exit(linked.returncode)
