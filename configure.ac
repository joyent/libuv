AC_INIT(libuv, 0.8.0)
AM_INIT_AUTOMAKE([foreign -Wall -Werror])
LIBUVABI="1:0:0"
AC_CONFIG_HEADERS([config.h]) dnl maybe useful in the future
AM_MAINTAINER_MODE
dnl no LT_INIT -- on purpose
AC_CONFIG_MACRO_DIR([m4])
dnl AC_PROG_CC
AC_PROG_CC_C89
NO_MINUS_C_MINUS_O
AM_PROG_CC_C_O
dnl do not use LT_INIT, because not all platforms support it.
AC_PROG_LIBTOOL

AC_CONFIG_FILES([src/unix/Makefile src/win/Makefile src/Makefile test/Makefile Makefile libuv.pc])

UV_CPPFLAGS="-I. -I../include -I../include/uv-private "
LINKFLAGS="-lm "

dnl platform conditionals
AM_CONDITIONAL([Darwin], [false])
AM_CONDITIONAL([Linux], [false])
AM_CONDITIONAL([SunOS], [false])
AM_CONDITIONAL([DragonFly], [false])
AM_CONDITIONAL([FreeBSD], [false])
AM_CONDITIONAL([NetBSD], [false])
AM_CONDITIONAL([OpenBSD], [false])
AM_CONDITIONAL([Cygwin], [false])

AM_CONDITIONAL([UNIXLIKE], [true])
dnl if the compiler is gcc add some extra options
if test "x$GCC" = "xyes"; then
   UV_CPPFLAGS+="--std=c89 -pedantic -Wextra -Wno-unused-parameter -D_GNU_SOURCE "
   AM_CONDITIONAL([USING_GCC], [true])
else
   AM_CONDITIONAL([USING_GCC], [false])
fi

AM_CONDITIONAL([NEEDEV], [true])
AM_CONDITIONAL([NEEDEIO], [true])
AM_CONDITIONAL([NEEDARES], [true])

AC_CHECK_HEADERS([libev/ev.h],
    AC_CHECK_LIB(ev, ev__run, AM_CONDITIONAL([NEEDEV], [false]),
        AC_WARN(Using builtin libev... libuv may not be redistributable)
    )
)
AC_CHECK_HEADERS([eio.h],
    AC_CHECK_LIB(eio, eio_channel_init, AM_CONDITIONAL([NEEDEIO], [false]),
        AC_WARN(Using builtin libeio... libuv may not be redistributable)
    )
)
AC_CHECK_HEADERS([ares.h],
    AC_CHECK_LIB(cares, ares_inet_pton, AM_CONDITIONAL([NEEDARES], [false]),
        AC_WARN(Using builtin libcares... libuv may not be redistributable)
    )
)

SUN_RUNNER_LIBS=''
EIO_STACK_SIZE="262144"
PLATFORM_CPPFLAGS="-D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 "
PLATFORM_INCLUDES="-I. -I../ -I../../include -I../../include/uv-private"
dnl os specific setup goes here
case $host in
  *-*-darwin*)
        UV_CPPFLAGS+="-D_DARWIN_USE_64_BIT_INODE=1"
        ARES_CONFIG="-Iares/config_darwin"
        EV_CONFIG="config_darwin.h"
        EIO_CONFIG="config_darwin.h"
        LINKFLAGS+="-framework CoreServices"
        AM_CONDITIONAL([Darwin], [true])
        ;;
  *-*-linux*)
        ARES_CONFIG="-Iares/config_linux"
        EV_CONFIG="config_linux.h"
        EIO_CONFIG="config_linux.h"
        LINKFLAGS+="-ldl -lrt"
        AM_CONDITIONAL([Linux], [true])
        ;;
  *-*-freebsd*)
        ARES_CONFIG="-Iares/config_freebsd"
        EV_CONFIG="config_freebsd.h"
        EIO_CONFIG="config_freebsd.h"
        LINKFLAGS+="-lkvm"
        AM_CONDITIONAL([FreeBSD], [true])
        ;;
  *-*-dragonfly*)
        ARES_CONFIG="-Iares/config_freebsd"
        EV_CONFIG="config_freebsd.h"
        EIO_CONFIG="config_freebsd.h"
        AM_CONDITIONAL([DragonFly], [true])
        ;;
  *-*-netbsd*)
        ARES_CONFIG="-Iares/config_netbsd"
        EV_CONFIG="config_netbsd.h"
        EIO_CONFIG="config_netbsd.h"
        AM_CONDITIONAL([NetBSD], [true])
        ;;
  *-*-solaris*)
dnl work around line 61 include/uv.h
        CPPFLAGS="-D_SSIZE_T_"
        if test "x$GCC" = "xyes"; then
            SUN_RUNNER_LIBS='-pthreads'
            LINKFLAGS+=' -pthreads '
            UV_CPPFLAGS+="-D__EXTENSIONS__ -D_XOPEN_SOURCE=500 -D_REENTRANT "
        else
            SUN_RUNNER_LIBS='-lpthread'
            LINKFLAGS+=' -lpthread '
dnl sunpro compiler support
            UV_CPPFLAGS+="-xc99=all -xCC -fast -D__EXTENSIONS__ -D_XOPEN_SOURCE=600 -D_REENTRANT"
dnl work around to prevent include/uv-private/uv-win.h from being included
            CPPFLAGS+=" -D__unix__"
        fi
        ARES_CONFIG="-Iares/config_sunos"
        EV_CONFIG="config_sunos.h"
        EIO_CONFIG="config_sunos.h"
        LINKFLAGS+="-mt -lsocket -lnsl -lkstat"
        AM_CONDITIONAL([SunOS], [true])
        ;;
  *-*-openbsd*)
        ARES_CONFIG="-Iares/config_openbsd"
        EV_CONFIG="config_openbsd.h"
        EIO_CONFIG="config_openbsd.h"
        LINKFLAGS+="-lkvm"
        AM_CONDITIONAL([OpenBSD], [true])
        ;;
  *-*-win32*):
        ARES_CONFIG="-Iares/config_win32"
        EV_CONFIG="config_cygwin.h"
        EIO_CONFIG="config_cygwin.h"
        AM_CONDITIONAL([Cygwin], [true])
dnl used to guard the makefiles
        AM_CONDITIONAL([UNIXLIKE], [false])
        ;;
  *-*-mingw*):
        ARES_CONFIG="-Iares/config_win32"
        EV_CONFIG="config_cygwin.h"
        EIO_CONFIG="config_cygwin.h"
        AM_CONDITIONAL([Cygwin], [true])
dnl used to guard the makefiles
        AM_CONDITIONAL([UNIXLIKE], [false])
        ;;
  *)
        AC_MSG_ERROR([Your platform $host_os is not currently supported])
        ;;
esac

dnl create packaging resources in contrib directory
AC_CONFIG_FILES([contrib/libuv.spec])
AC_CONFIG_FILES([contrib/libuv_sun.sh])

AC_SUBST(PLATFORM_INCLUDES)
AC_SUBST(PLATFORM_CPPFLAGS)
AC_SUBST(EIO_STACK_SIZE)
AC_SUBST(CPPFLAGS)
AC_SUBST(SUN_RUNNER_LIBS)
AC_SUBST(ARES_CONFIG)
AC_SUBST(EV_CONFIG)
AC_SUBST(EIO_CONFIG)
AC_SUBST(LIBUVABI)
AC_SUBST(UV_CPPFLAGS)
AC_SUBST(LINKFLAGS)
AC_OUTPUT
