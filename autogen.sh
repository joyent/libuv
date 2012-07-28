#!/usr/bin/env bash
set -x

#fix for solaris
if [ ! -d m4 ]; then
    mkdir m4
fi

#fix for OSX
alias libtoolize=$(type -p glibtoolize libtoolize)

libtoolize --copy --force && \
	aclocal -I m4 $AC_LOCAL_FLAGS && \
	autoheader && \
	automake --include-deps --add-missing --foreign && \
	autoconf
