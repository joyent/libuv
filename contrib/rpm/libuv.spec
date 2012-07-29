Name:		libuv
Version:	0.8.0
Release:	1%{?dist}
Summary:	libuv is a new platform layer for Node.

Group:		System Environment/Libraries
#According to http://en.wikipedia.org/wiki/Nodejs
#the license is MIT.  The license file itself
#does not make that abundantly clear.
License:	MIT
URL:		http://nodejs.org
Source0:	%{name}-%{version}.tar.gz

#Fedora 17 doesn't have the patches required
#to get around the internal requirements of
#libuv.
BuildRequires:	c-ares-devel
BuildRequires:	libeio-devel
BuildRequires:	libev-devel

%description
Libuv is a new platform layer for Node. Its purpose is to abstract IOCP on 
Windows and libev on Unix systems. We intend to eventually contain all 
platform differences in this library.

%package devel
Summary:	Development headers and libraries for %{name}
Group:		Development/Libraries
Requires:	%{name} = %{version}-%{release}


%description devel
Development headers and libraries for %{name}


%package static
Summary:	Static library for %{name}
Group:		Development/Libraries
Requires:	%{name}-devel = %{version}-%{release}


%description static
Static library for %{name}


%prep
%setup -q


%build
%configure
make %{?_smp_mflags}
#don't use make check it breaks mock
# make check


%install
make install DESTDIR=%{buildroot}


%post -p /sbin/ldconfig


%postun -p /sbin/ldconfig


%files
%doc LICENSE README.md AUTHORS
%defattr(-, root, root, -)
%{_libdir}/%{name}.so.*
%exclude %{_libdir}/%{name}.la


%files devel
%doc LICENSE README.md AUTHORS
%defattr(-, root, root, -)
%{_libdir}/%{name}.so
%{_libdir}/pkgconfig/%{name}.pc
%dir %{_includedir}/%{name}
%dir %{_includedir}/%{name}/uv-private
%{_includedir}/%{name}/*.h
%{_includedir}/%{name}/uv-private/*.h
#can't easily determine if anything is in compat
%{_includedir}/%{name}/compat


%files static
%doc LICENSE README.md AUTHORS
%defattr(-, root, root, -)
%{_libdir}/%{name}.a


%changelog
* Sat Jul 28 2012 Justin Venus <justin.venus@gmail.com> 0.8.0-1
- Creating package for libuv.
