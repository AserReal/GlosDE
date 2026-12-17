#!/usr/bin/env bash
set -Eeuo pipefail

# Build and optionally install GLODE/GlosBar as an RPM.
# Put this script beside glode.cpp. A default glosbar.conf is generated if absent.

APP=glode
VERSION="${VERSION:-1.0.0}"
RELEASE="${RELEASE:-1}"
ARCH="$(rpm --eval '%{_arch}')"
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
WORK="${ROOT}/.rpm-build"
TOP="${WORK}/rpmbuild"
SOURCES="${TOP}/SOURCES"
SPECS="${TOP}/SPECS"

for tool in g++ rpm rpmbuild tar; do
  command -v "$tool" >/dev/null 2>&1 || {
    echo "Missing build tool: $tool" >&2
    echo "Install: rpm-build gcc-c++ make SDL2-devel SDL2_ttf-devel mesa-libGL-devel" >&2
    exit 1
  }
done

[[ -f "${ROOT}/glode.cpp" ]] || {
  echo "ERROR: glode.cpp must be in the same directory as build.sh" >&2
  exit 1
}

if [[ ! -f "${ROOT}/glosbar.conf" ]]; then
  cat > "${ROOT}/glosbar.conf" <<'CONF'
# Format: Display name|Command|RGB hex color (without #)
# Commands are launched by the user's shell environment.
Terminal|x-terminal-emulator|3FD0C9
Files|xdg-open "$HOME"|8B7CFF
Browser|xdg-open https://example.com|F59E0B
Settings|gnome-control-center|55C2A3
CONF
  echo "Created starter glosbar.conf"
fi

mkdir -p "$SOURCES" "$SPECS"
STAGE="${WORK}/stage"
rm -rf "$STAGE"
mkdir -p "$STAGE"
install -m 0644 "${ROOT}/glode.cpp" "$STAGE/glode.cpp"
install -m 0644 "${ROOT}/glosbar.conf" "$STAGE/glosbar.conf"

cat > "$STAGE/glode-launcher" <<'LAUNCH'
#!/usr/bin/env bash
set -e
# Keep the app's relative glosbar.conf lookup working after installation.
cd "${XDG_CONFIG_HOME:-$HOME/.config}/glode"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-wayland}"
exec /usr/bin/glode "$@"
LAUNCH
chmod 0755 "$STAGE/glode-launcher"

cat > "$STAGE/glode.desktop" <<'DESKTOP'
[Desktop Entry]
Version=1.0
Type=Application
Name=GLODE
GenericName=Wayland Glass Dock
Comment=GlosBar dock and GlosGlas desktop interface
Exec=/usr/bin/glode-launcher
Icon=applications-graphics
Terminal=false
Categories=Utility;DesktopSettings;
StartupNotify=true
DESKTOP

cat > "$STAGE/glode-autostart.desktop" <<'AUTOSTART'
[Desktop Entry]
Type=Application
Name=GLODE
Comment=Start the GLODE dock when the desktop session starts
Exec=/usr/bin/glode-launcher
Terminal=false
X-GNOME-Autostart-enabled=true
AUTOSTART

mkdir -p "${STAGE}/glode-${VERSION}"
cp -a "${STAGE}/." "${STAGE}/glode-${VERSION}/"
tar -C "$STAGE" -czf "${SOURCES}/glode-${VERSION}.tar.gz" "glode-${VERSION}"
cat > "${SPECS}/glode.spec" <<SPEC
Name:           glode
Version:        ${VERSION}
Release:        ${RELEASE}%{?dist}
Summary:        GlosBar dock and GlosGlas desktop interface
License:        MIT
URL:            https://example.invalid/glode
Source0:        glode-%{version}.tar.gz
BuildRequires:  gcc-c++
BuildRequires:  SDL2-devel
BuildRequires:  SDL2_ttf-devel
BuildRequires:  mesa-libGL-devel
Requires:       SDL2
Requires:       SDL2_ttf
Requires:       mesa-libGL
Requires:       dejavu-sans-fonts
Requires:       xdg-utils
Requires:       NetworkManager
Requires:       brightnessctl
Requires:       wireplumber
BuildArch:      %{_arch}

%description
GLODE is a small SDL2/OpenGL desktop dock featuring GlosBar and GlosGlas
visual effects. It runs as a regular Wayland/X11 desktop application.

%prep
%autosetup -n .

%build
%{__cxx} %{optflags} -std=c++17 -DGL_GLEXT_PROTOTYPES glode.cpp -o glode \\
  $(pkg-config --cflags --libs sdl2 SDL2_ttf) -lGL

%install
rm -rf %{buildroot}
install -Dpm0755 glode %{buildroot}%{_bindir}/glode
install -Dpm0755 glode-launcher %{buildroot}%{_bindir}/glode-launcher
install -Dpm0644 glode.desktop %{buildroot}%{_datadir}/applications/glode.desktop
install -Dpm0644 glode-autostart.desktop %{buildroot}%{_datadir}/glode/glode-autostart.desktop
install -Dpm0644 glosbar.conf %{buildroot}%{_datadir}/glode/glosbar.conf
install -Dpm0644 glosbar.conf %{buildroot}%{_sysconfdir}/skel/.config/glode/glosbar.conf

%post
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database -q %{_datadir}/applications || :
fi

%files
%{_bindir}/glode
%{_bindir}/glode-launcher
%{_datadir}/applications/glode.desktop
%{_datadir}/glode/glode-autostart.desktop
%{_datadir}/glode/glosbar.conf
%config(noreplace) %{_sysconfdir}/skel/.config/glode/glosbar.conf

%changelog
* Thu Dec 17 2026 GLODE Maintainer <noreply@example.invalid> - ${VERSION}-${RELEASE}
- Initial RPM package
SPEC

# Make sure the launcher creates a per-user config from the packaged default.
cat > "${STAGE}/glode-launcher" <<'LAUNCH'
#!/usr/bin/env bash
set -e
CONFIG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/glode"
mkdir -p "$CONFIG_DIR"
if [[ ! -f "$CONFIG_DIR/glosbar.conf" ]]; then
  install -m 0644 /usr/share/glode/glosbar.conf "$CONFIG_DIR/glosbar.conf"
fi
cd "$CONFIG_DIR"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-wayland}"
exec /usr/bin/glode "$@"
LAUNCH
chmod 0755 "${STAGE}/glode-launcher"
rm -rf "${STAGE}/glode-${VERSION}"
mkdir -p "${STAGE}/glode-${VERSION}"
cp -a "${STAGE}/." "${STAGE}/glode-${VERSION}/"
tar -C "$STAGE" -czf "${SOURCES}/glode-${VERSION}.tar.gz" "glode-${VERSION}"

rpmbuild --define "_topdir ${TOP}" -ba "${SPECS}/glode.spec"
RPM="$(find "${TOP}/RPMS" -type f -name "glode-${VERSION}-${RELEASE}*.rpm" -print -quit)"
[[ -n "$RPM" ]] || { echo "RPM build finished but package was not found." >&2; exit 1; }
cp -f "$RPM" "${ROOT}/"
echo
echo "Built: ${ROOT}/$(basename "$RPM")"

if [[ "${1:-}" == "--install" ]]; then
  echo "Installing RPM..."
  if command -v dnf >/dev/null 2>&1; then
    sudo dnf install -y "$RPM"
  elif command -v zypper >/dev/null 2>&1; then
    sudo zypper --non-interactive install "$RPM"
  else
    sudo rpm -Uvh --replacepkgs "$RPM"
  fi

  # Enable autostart for the current user (opt-in by --autostart).
  if [[ "${2:-}" == "--autostart" ]]; then
    mkdir -p "${XDG_CONFIG_HOME:-$HOME/.config}/autostart"
    install -m 0644 "${STAGE}/glode-autostart.desktop" \
      "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/glode.desktop"
    echo "GLODE autostart enabled for this user."
  fi
fi

echo "Launch from your application menu: GLODE"
echo "Optional: $0 --install --autostart"
