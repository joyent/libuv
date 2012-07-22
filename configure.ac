AC_INIT
AM_INIT_AUTOMAKE(libuv,0.01)
LIBUVABI="1:0:0"
AC_CONFIG_HEADERS([config.h]) #maybe useful in the future
AM_MAINTAINER_MODE

AC_CONFIG_MACRO_DIR([m4])
AC_PROG_CC_STDC
LT_INIT

AC_CONFIG_FILES([Makefile])

UV_CPPFLAGS="-Isrc -Iinclude -Iinclude/uv-private "
LINKFLAGS="-lm "

#platform conditionals
AM_CONDITIONAL([Darwin], [false])
AM_CONDITIONAL([Linux], [false])
AM_CONDITIONAL([SunOS], [false])
AM_CONDITIONAL([DragonFly], [false])
AM_CONDITIONAL([FreeBSD], [false])
AM_CONDITIONAL([NetBSD], [false])
AM_CONDITIONAL([OpenBSD], [false])
AM_CONDITIONAL([MSVC], [false])

#if the compiler is gcc add some extra options
if test "x$GCC" = "xyes"; then
   UV_CPPFLAGS+="-pedantic -Wextra -Wno-unused-parameter "
fi

#determine whether or not we need internal lib resources
AC_CHECK_HEADERS([event.h],
    AC_TRY_COMPILE([#include <event.h>],
        [switch (EVLOOP_NONBLOCK) { case EVLOOP_NONBLOCK: break; }],
        [needev=0], [needev=1]), [needev=1]
)
AM_CONDITIONAL([NEEDEV], [test $needev==1])
#FIXME detect this
AM_CONDITIONAL([NEEDEIO], [true])
#FIXME detect this
AM_CONDITIONAL([NEEDARES], [true])

#FIXME finish platform support
#os specific setup goes here
case $host_os in
  darwin*)
        # Do something specific for mac
        UV_CPPFLAGS+="-D_DARWIN_USE_64_BIT_INODE=1"
        ARES_CONFIG="-Isrc/ares/config_darwin"
        EV_CONFIG="config_darwin.h"
        EIO_CONFIG="config_darwin.h"
        LINKFLAGS+="-framework CoreServices"
        AM_CONDITIONAL([Darwin], [true])
        ;;
  linux*)
        UV_CPPFLAGS+="-D_GNU_SOURCE"
        ARES_CONFIG="-Isrc/ares/config_linux"
        EV_CONFIG="config_linux.h"
        EIO_CONFIG="config_linux.h"
        LINKFLAGS+="-ldl -lrt"
        AM_CONDITIONAL([Linux], [true])
        ;;
  *BSD*)
        # Do something specific for BSD
        ;;
  *mingw*):
        AM_CONDITIONAL([MSVC], [true])
        ;;
  *)
        #Default Case
        AC_MSG_ERROR([Your platform $host_os is not currently supported])
        ;;
esac

AC_SUBST(ARES_CONFIG)
AC_SUBST(EV_CONFIG)
AC_SUBST(EIO_CONFIG)
AC_SUBST(LIBUVABI)
AC_SUBST(UV_CPPFLAGS)
AC_SUBST(LINKFLAGS)
AC_OUTPUT
