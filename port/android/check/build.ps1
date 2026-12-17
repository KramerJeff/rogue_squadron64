param([switch]$Install)

$ErrorActionPreference = "Stop"
$here = $PSScriptRoot
$root = (Resolve-Path "$here\..\..\..").Path
$out = Join-Path $root "build\android-check"
$sdl = Join-Path $root "build\sdl2\SDL2-2.30.12"
$sdk = if ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { "$env:LOCALAPPDATA\Android\Sdk" }
if (-not $env:JAVA_HOME) { $env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr" }
$java = "$env:JAVA_HOME\bin"
$tools = Get-ChildItem "$sdk\build-tools" | Sort-Object Name | Select-Object -Last 1 -ExpandProperty FullName
$platform = Get-ChildItem "$sdk\platforms" | Sort-Object Name | Select-Object -Last 1 -ExpandProperty FullName
$jar = "$platform\android.jar"

function Invoke-Tool {
    param([string]$exe)
    $ErrorActionPreference = "Continue"
    & $exe @args 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw "$exe failed with exit $LASTEXITCODE" }
}

$wslHere = "/mnt/" + $here.Substring(0, 1).ToLower() + $here.Substring(2).Replace('\', '/')
Invoke-Tool wsl.exe -d Ubuntu-24.04 bash "$wslHere/build_native.sh"

if (Test-Path $out) { Remove-Item -Recurse -Force "$out\classes", "$out\dex", "$out\*.apk" -ErrorAction SilentlyContinue }
New-Item -ItemType Directory -Force "$out\classes", "$out\dex" | Out-Null

Invoke-Tool "$tools\aapt2.exe" link -o "$out\base.apk" --manifest "$here\AndroidManifest.xml" -I $jar
$sources = @(Get-ChildItem -Recurse "$here\src" -Filter *.java | Select-Object -ExpandProperty FullName)
$sources += Get-ChildItem -Recurse "$sdl\android-project\app\src\main\java\org\libsdl\app" -Filter *.java | Select-Object -ExpandProperty FullName
Invoke-Tool "$java\javac.exe" --release 17 -nowarn -classpath $jar -d "$out\classes" @sources
$classes = Get-ChildItem -Recurse "$out\classes" -Filter *.class | Select-Object -ExpandProperty FullName
Invoke-Tool "$tools\d8.bat" --release --min-api 33 --lib $jar --output "$out\dex" @classes
Copy-Item "$out\base.apk" "$out\unaligned.apk"
Push-Location "$out\dex"
try { Invoke-Tool "$java\jar.exe" -uf "$out\unaligned.apk" classes.dex } finally { Pop-Location }
Push-Location $out
try { Invoke-Tool "$java\jar.exe" -uf "$out\unaligned.apk" lib/arm64-v8a/libSDL2.so lib/arm64-v8a/libmain.so } finally { Pop-Location }
Invoke-Tool "$tools\zipalign.exe" -f -p 4 "$out\unaligned.apk" "$out\aligned.apk"

$keystore = "$out\debug.keystore"
if (-not (Test-Path $keystore)) {
    Invoke-Tool "$java\keytool.exe" -genkeypair -keystore $keystore -storepass android -keypass android -alias check -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=rs64 check debug"
}
Invoke-Tool "$tools\apksigner.bat" sign --ks $keystore --ks-pass pass:android --key-pass pass:android --out "$out\check.apk" "$out\aligned.apk"
Write-Output "built $out\check.apk"

if ($Install) {
    $adb = "$sdk\platform-tools\adb.exe"
    Invoke-Tool $adb install -r "$out\check.apk"
    Invoke-Tool $adb logcat -c
    Invoke-Tool $adb shell am start -n rs64.check/.CheckActivity
}
