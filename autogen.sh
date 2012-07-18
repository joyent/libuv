#!/bin/sh

#b/c i am lazy and don't want to remember the right commands

libtoolize --copy --force && \
	aclocal -I m4 $AC_LOCAL_FLAGS && \
	autoheader && \
	automake --include-deps --add-missing --foreign && \
	autoconf
