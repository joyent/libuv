AC_INIT(libuv, 0.8.0)
AM_INIT_AUTOMAKE([foreign -Wall -Werror])
LIBUVABI="1:0:0"
AC_CONFIG_HEADERS([config.h]) dnl maybe useful in the future
AM_MAINTAINER_MODE
dnl no LT_INIT -- on purpose
AC_CONFIG_MACRO_DIR([m4])
AC_PROG_CC
AC_PROG_CC_STDC
AM_PROG_CC_C_O
dnl do not use LT_INIT, because not all platforms support it.
AC_PROG_LIBTOOL

AC_CONFIG_FILES([src/unix/Makefile src/win/Makefile test/Makefile Makefile libuv.pc])

UV_CPPFLAGS="-I../ -I../../include -I../../include/uv-private "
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
   UV_CPPFLAGS+="-pedantic -Wextra -Wno-unused-parameter -D_GNU_SOURCE "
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
dnl os specific setup goes here
case $host in
  *-*-darwin*)
        UV_CPPFLAGS+="-D_DARWIN_USE_64_BIT_INODE=1"
        ARES_CONFIG="-I../ares/config_darwin"
        EV_CONFIG="config_darwin.h"
        EIO_CONFIG="config_darwin.h"
        LINKFLAGS+="-framework CoreServices"
        AM_CONDITIONAL([Darwin], [true])
        ;;
  *-*-linux*)
        ARES_CONFIG="-I../ares/config_linux"
        EV_CONFIG="config_linux.h"
        EIO_CONFIG="config_linux.h"
        LINKFLAGS+="-ldl -lrt"
        AM_CONDITIONAL([Linux], [true])
        ;;
  *-*-freebsd*)
        ARES_CONFIG="-I../ares/config_freebsd"
        EV_CONFIG="config_freebsd.h"
        EIO_CONFIG="config_freebsd.h"
        LINKFLAGS+="-lkvm"
        AM_CONDITIONAL([FreeBSD], [true])
        ;;
  *-*-dragonfly*)
        ARES_CONFIG="-I../ares/config_freebsd"
        EV_CONFIG="config_freebsd.h"
        EIO_CONFIG="config_freebsd.h"
        AM_CONDITIONAL([DragonFly], [true])
        ;;
  *-*-netbsd*)
        ARES_CONFIG="-I../ares/config_netbsd"
        EV_CONFIG="config_netbsd.h"
        EIO_CONFIG="config_netbsd.h"
        AM_CONDITIONAL([NetBSD], [true])
        ;;
  *-*-solaris*)
        if test "x$GCC" = "xyes"; then
            UV_CPPFLAGS+="-D__EXTENSIONS__ -D_XOPEN_SOURCE=600 "
            UV_CPPFLAGS+="-D_BSD_SOURCE -D_POSIX_C_SOURCE=200112 "
            UV_CPPFLAGS+="-D__POSIX__ -D_ALL_SOURCE "
            SUN_RUNNER_LIBS='-pthreads'
        else
            dnl sunpro compiler support
            SUN_RUNNER_LIBS='-lpthread'
            UV_CPPFLAGS+="-D__EXTENSIONS__ -D_GNU_SOURCE -D__POSIX__ -xc99 "
            UV_CPPFLAGS+="-D_BSD_SOURCE -D_POSIX_C_SOURCE=200112 "
            UV_CPPFLAGS+="-D_XOPEN_SOURCE=600 -D_ALL_SOURCE "
            dnl work around line 61 include/uv.h
            UV_CPPFLAGS+="-D_SSIZE_T_ "
        fi
        ARES_CONFIG="-I../ares/config_sunos"
        EV_CONFIG="config_sunos.h"
        EIO_CONFIG="config_sunos.h"
        LINKFLAGS+="-lsocket -lnsl -lkstat"
        AM_CONDITIONAL([SunOS], [true])
        ;;
  *-*-openbsd*)
        ARES_CONFIG="-I../ares/config_openbsd"
        EV_CONFIG="config_openbsd.h"
        EIO_CONFIG="config_openbsd.h"
        LINKFLAGS+="-lkvm"
        AM_CONDITIONAL([OpenBSD], [true])
        ;;
  *-*-win32*):
        ARES_CONFIG="-Isrc/ares/config_win32"
        EV_CONFIG="config_cygwin.h"
        EIO_CONFIG="config_cygwin.h"
        AM_CONDITIONAL([Cygwin], [true])
dnl used to guard the makefiles
        AM_CONDITIONAL([UNIXLIKE], [false])
        ;;
  *-*-mingw*):
        ARES_CONFIG="-Isrc/ares/config_win32"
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

AC_SUBST(SUN_RUNNER_LIBS)
AC_SUBST(ARES_CONFIG)
AC_SUBST(EV_CONFIG)
AC_SUBST(EIO_CONFIG)
AC_SUBST(LIBUVABI)
AC_SUBST(UV_CPPFLAGS)
AC_SUBST(LINKFLAGS)
AC_OUTPUT
