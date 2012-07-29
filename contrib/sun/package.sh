#!/bin/sh -e

#Original Author: Justin Venus <justin.venus@gmail.com>

#Example build script to make a package for Solaris.
#a more sophisticated script would split the package
#into multiple components.

IDEAL_COMPILER="http://www.oracle.com/technetwork/server-storage/solarisstudio/downloads/index.html" 

PACKAGE="libuv"
VERSION="0.8.0"
CLASSES=none
CATEGORY="library"
VENDOR="joyent"
PSTAMP=`date +%d%b%Y`
EMAIL=${EMAIL-"INVALID"}
ARCH=`uname -p`
SOURCE0=/tmp/${PACKAGE}-${VERSION}.tar.gz
URL="http://nodejs.org"
TMP_PATH="/tmp/${PACKAGE}-${VERSION}"
PKG_BUILD_ROOT="/tmp/${PACKAGE}-${VERSION}-build_root"

PREFIX="/usr"

#preprep
id | grep root 2>&1 >/dev/null
if [ $? -ne 0 ];then
	printf "Please run this build script as root\n"
	exit 1
fi
if [ ${EMAIL} == "INVALID" ]; then
	printf "You must set the environment variable 'EMAIL' to package.\n"
        exit 1
fi

test -d ${PKG_BUILD_ROOT} && rm -rf ${PKG_BUILD_ROOT}
mkdir -p ${PKG_BUILD_ROOT} 
test -d ${TMP_PATH} && rm -rf ${TMP_PATH}

printf "If you encounter any build issues you can get the\n"
printf "solaris studio compiler suite from here:\n"
printf "\n${IDEAL_COMPILER}\n\n"

printf "The following environment variables will influence the build:\n"
printf "CC CFLAGS LDFLAGS\n"

sleep 2

#house keeping
set -x
umask 022

LANG=C
export LANG
unset DISPLAY || :

#prep
cd /tmp/
gzip -dc ${SOURCE0} | tar xf -
cd ${TMP_PATH}
./configure --prefix=${PREFIX} || exit 1

#build
make || exit 1

#install
make DESTDIR=${PKG_BUILD_ROOT} install || exit 1

#remove the libarchive file
rm -f ${PKG_BUILD_ROOT}${PREFIX}/lib/libuv.la

#create the package definitions
printf "i pkginfo\n" > ${TMP_PATH}/Prototype
printf "i checkinstall\n" >> ${TMP_PATH}/Prototype

#skip directories, solaris will complensate for this.
find ${PKG_BUILD_ROOT}/ ! -type d -print | pkgproto | sed "s@${PKG_BUILD_ROOT}@@g" >> ${TMP_PATH}/Prototype
if [ $? -ne 0 ];then
        exit 1
fi

#basic information for pkginfo to query
cat<<EOF > ${TMP_PATH}/pkginfo
PKG="${PACKAGE}"
NAME="${PACKAGE} $VERSION"
VERSION="$VERSION"
ARCH="$ARCH"
CLASSES="${CLASSES}"
CATEGORY="${CATEGORY}"
VENDOR=${VENDOR}
PSTAMP="${PSTAMP}"
EMAIL="${EMAIL}"
ISTATES="S s 1 2 3"
RSTATES="S s 1 2 3"
BASEDIR="/"
EOF

#create a script to run prior to installation
#this one checks that our architecture matches the package.
cat<<EOF > ${TMP_PATH}/checkinstall
#!/bin/sh

expected_platform="$ARCH"
platform=\`uname -p\`

if [ \${platform} != \${expected_platform} ];then
	printf "\n\n\n\tThis package must be installed on a \${expected_platform} architecture\n"
	printf "\tAborting Installation.\n\n\n"
        exit 1
fi

exit 0
EOF

#create package
test -d /var/tmp/${PACKAGE} && rm -rf /var/tmp/${PACKAGE}
mkdir -p /var/tmp/${PACKAGE}
pkgmk -o -r ${PKG_BUILD_ROOT} -d /var/tmp/${PACKAGE} -f ${TMP_PATH}/Prototype
if [ $? -ne 0 ];then
	exit 1
fi

pkgfile="${PACKAGE}.${VERSION}.`uname -p | tr '[a-z]' '[A-Z]'`.Solaris.pkg"
printf "Writing: $pkgfile to /tmp\n"

#convert the package to a datastream
#this allows us to install from a url
pkgtrans -s /var/tmp/${PACKAGE} /tmp/${pkgfile} all

cd /

#clean up
if [ -d /var/tmp/${PACKAGE} ];then
	rm -rf /var/tmp/${PACKAGE}
fi

if [ -d ${TMP_PATH} ];then
	rm -rf ${TMP_PATH}
fi

if [ -d ${PKG_BUILD_ROOT} ];then
	rm -rf ${PKG_BUILD_ROOT}
fi

exit 0
