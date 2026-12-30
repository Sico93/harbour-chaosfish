Name:       harbour-chaosfish
Summary:    Fahrplan und Aufzeichnungen des Chaos Communication Congress
Version:    1.0.2
Release:    1
License:    GPLv3 and CC-BY-SA
URL:        https://github.com/Sico93/harbour-chaosfish
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   qt5-qtdeclarative-import-multimedia
Requires:   qml(Nemo.KeepAlive)
Requires:   qml(Nemo.Notifications)
Requires:   qml(Amber.Mpris)
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.3
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Gui)
BuildRequires:  pkgconfig(Qt5Network)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5Sql)
BuildRequires:  cmake
BuildRequires:  desktop-file-utils
BuildRequires:  qt5-qttools-linguist

%description
Fahrplan des Chaos Communication Congress mit Filter nach Aufzeichnungsstatus.
Später: Watchlist, Erinnerungen und Wiedergabe der Aufzeichnungen von media.ccc.de.
Wird überwiegend mit KI-Unterstützung (Claude Code) entwickelt.

%prep
%setup -q -n %{name}-%{version}

%build
cmake -S . -B build \
    -DCMAKE_INSTALL_PREFIX=%{_prefix} \
    -DCMAKE_BUILD_TYPE=Release \
    -DCHAOSFISH_BUILD_APP=ON \
    -DBUILD_TESTING=OFF
cmake --build build -- %{?_smp_mflags}

%install
rm -rf %{buildroot}
DESTDIR=%{buildroot} cmake --install build
desktop-file-install --delete-original \
    --dir %{buildroot}%{_datadir}/applications \
    %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
