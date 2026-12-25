#!/bin/bash
# Packs the built plugin into a double-click macOS installer (.pkg) in the "dist" folder.
set -e
cd "$(dirname "$0")"

NAME="OutCold Chord Generator"
VST=$(find build -type d -name "$NAME.vst3" -path "*_artefacts*" | head -n1)
AU=$(find build -type d -name "$NAME.component" -path "*_artefacts*" | head -n1)
if [ -z "$VST" ]; then echo "Build the plugin first (run build.sh)."; exit 1; fi

rm -rf pkgroot pkgscripts dist
mkdir -p "pkgroot/Library/Audio/Plug-Ins/VST3" "pkgroot/Library/Audio/Plug-Ins/Components" pkgscripts dist
cp -R "$VST" "pkgroot/Library/Audio/Plug-Ins/VST3/"
codesign --force --deep -s - "pkgroot/Library/Audio/Plug-Ins/VST3/$NAME.vst3" || true
if [ -n "$AU" ]; then
  cp -R "$AU" "pkgroot/Library/Audio/Plug-Ins/Components/"
  codesign --force --deep -s - "pkgroot/Library/Audio/Plug-Ins/Components/$NAME.component" || true
fi

# After installing, make macOS notice the new Audio Unit right away
cat > pkgscripts/postinstall <<'POST'
#!/bin/bash
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
exit 0
POST
chmod +x pkgscripts/postinstall

pkgbuild --root pkgroot \
         --scripts pkgscripts \
         --identifier com.outcold.chordgenerator \
         --version 1.4.0 \
         --install-location / \
         "dist/$NAME Installer.pkg"
rm -rf pkgroot pkgscripts
echo "Installer ready: dist/$NAME Installer.pkg"
