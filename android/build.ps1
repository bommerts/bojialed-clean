$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$srcMain = Join-Path $scriptDir "app\src\main"
$buildDir = Join-Path $scriptDir "build"
$genDir = Join-Path $buildDir "gen"
$objDir = Join-Path $buildDir "obj"
$dexDir = Join-Path $buildDir "dex"
$testObjDir = Join-Path $buildDir "test_obj"

New-Item -ItemType Directory -Force -Path $buildDir, $genDir, $objDir, $dexDir, $testObjDir | Out-Null

$sdk = $env:ANDROID_HOME
if (-not $sdk) { $sdk = "$env:LOCALAPPDATA\Android\Sdk" }
if (-not (Test-Path $sdk)) { throw "Android SDK not found at $sdk" }

$platformJar = Join-Path $sdk "platforms\android-35\android.jar"
if (-not (Test-Path $platformJar)) {
    $platformJar = (Get-ChildItem "$sdk\platforms\android-*\android.jar" | Sort-Object FullName -Descending | Select-Object -First 1).FullName
}
$buildTools = (Get-ChildItem "$sdk\build-tools" | Sort-Object Name -Descending | Select-Object -First 1).FullName
$aapt2 = Join-Path $buildTools "aapt2.exe"
$d8 = Join-Path $buildTools "d8.bat"
$zipalign = Join-Path $buildTools "zipalign.exe"
$apksigner = Join-Path $buildTools "apksigner.bat"

Write-Host "Using platform: $platformJar"
Write-Host "Using build-tools: $buildTools"

Write-Host "=== 1. Running Android protocol unit tests ==="
& javac -d $testObjDir "$srcMain\java\com\local\bojialedclean\BjProtocol.java" "$scriptDir\test\BjProtocolTest.java"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& java -cp $testObjDir BjProtocolTest
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "=== 2. Compiling Android resources with aapt2 ==="
$resZip = Join-Path $buildDir "res.zip"
& $aapt2 compile --dir "$srcMain\res" -o $resZip
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$unalignedApk = Join-Path $buildDir "BojiaLedClean-unaligned.apk"
& $aapt2 link -I $platformJar --manifest "$srcMain\AndroidManifest.xml" --min-sdk-version 26 --target-sdk-version 35 --java $genDir -o $unalignedApk $resZip
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "=== 3. Compiling Java sources ==="
$javaFiles = @(Get-ChildItem -Path "$srcMain\java" -Recurse -Filter "*.java" | ForEach-Object { $_.FullName })
$genFiles = @(Get-ChildItem -Path $genDir -Recurse -Filter "*.java" | ForEach-Object { $_.FullName })
& javac -source 11 -target 11 -Xlint:deprecation -classpath $platformJar -d $objDir @javaFiles @genFiles
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "=== 4. Converting classes to DEX with d8 ==="
$classFiles = @(Get-ChildItem -Path $objDir -Recurse -Filter "*.class" | ForEach-Object { $_.FullName })
& $d8 --min-api 26 --lib $platformJar --output $dexDir @classFiles
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "=== 5. Packaging DEX into APK ==="
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::Open($unalignedApk, [System.IO.Compression.ZipArchiveMode]::Update)
try {
    $existing = $zip.GetEntry("classes.dex")
    if ($existing) { $existing.Delete() }
    [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, (Join-Path $dexDir "classes.dex"), "classes.dex", [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
} finally {
    $zip.Dispose()
}

Write-Host "=== 6. Aligning and signing APK ==="
$alignedApk = Join-Path $buildDir "BojiaLedClean.apk"
& $zipalign -f -p 4 $unalignedApk $alignedApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$keystore = Join-Path $buildDir "debug.keystore"
if (-not (Test-Path $keystore)) {
    $prevErr = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & keytool -genkeypair -keystore $keystore -storepass android -alias androiddebugkey -keypass android -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=BojiaLedClean,O=Local,C=US" 2>&1 | Out-Null
    $ktExit = $LASTEXITCODE
    $ErrorActionPreference = $prevErr
    if ($ktExit -ne 0) { exit $ktExit }
}

& $apksigner sign --ks $keystore --ks-pass pass:android --key-pass pass:android --ks-key-alias androiddebugkey $alignedApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$verifyOut = & $apksigner verify --verbose $alignedApk
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$verifyOut | Select-Object -First 8

$versionedApk = Join-Path $buildDir "BojiaLedClean-1.0.0.apk"
Copy-Item -Force $alignedApk $versionedApk
Get-Item $alignedApk, $versionedApk | Select-Object Name, Length
Write-Host "=== Android build succeeded: $versionedApk ==="
