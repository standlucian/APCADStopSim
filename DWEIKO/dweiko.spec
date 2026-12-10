Summary: Nuclear scattering at intermediate and high energies
%define version 1
%define release 11
Name: dweiko
Version: %{version}
Release: %{release}%{dist}
License: public domain
Vendor: Nigel Warr
Group: Applications/Analysis
Source: /usr/src/redhat/SOURCES/dweiko.tar.gz
BuildRoot: /tmp/package_%{name}-%{version}.%{release}

%description

The program dweiko is the MSU code for calculating Coulomb excitation for
intermediate and high energies.

%prep
%setup

%build
make

%install
make ROOT="$RPM_BUILD_ROOT" install

%files
%defattr(-,root,root)
/usr/bin/dweiko
/usr/share/man/man1/dweiko.1.gz
%doc CPC_152_p317-340.pdf
