param([string]$SdkPath=$env:PS5_PAYLOAD_SDK,[string]$HostCompiler='gcc')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    if (-not $SdkPath -or -not (Test-Path -LiteralPath (Join-Path $SdkPath 'target/include'))) {
        throw 'Pass -SdkPath or set PS5_PAYLOAD_SDK to an installed PS5 payload SDK (tested: v0.43).'
    }
    python tools/prepare_assets.py
    if ($LASTEXITCODE -ne 0) { throw 'Preparation des ressources echouee' }
    New-Item -ItemType Directory -Force -Path build,dist | Out-Null
    $compiler=(Get-Command clang.exe).Source
    $linker=Join-Path (Split-Path $compiler) 'ld.lld.exe'
    $target=Join-Path $SdkPath 'target'
    $objects=@()
    foreach($name in @('core','closeflow','manager_status','game_name','i18n','platform_ps5','main_ps5')) {
        $obj="build/$name.o"; $objects+=$obj
        & $compiler -target x86_64-sie-ps5 -isysroot $SdkPath -isystem "$target/include" -Ibuild -Isrc -fno-stack-protector -fno-plt -femulated-tls -fstack-usage -Wframe-larger-than=32768 -O2 -Wall -Wextra -Werror -Wno-unused-function -c "src/$name.c" -o $obj
        if ($LASTEXITCODE -ne 0) { throw "Compilation echouee: $name" }
    }
    & $linker -m elf_x86_64 -pie --eh-frame-hdr -z max-page-size=0x4000 -T "$SdkPath/ldscripts/elf_x86_64.x" --hash-style=gnu --unresolved-symbols=report-all -o dist/shadowkraken.elf @objects "$target/lib/crt1.o" "-L$target/lib" -lc -lkernel_web -lSceLibcInternal -lSceNet -lSceSystemService -lSceUserService -lSceAppInstUtil
    if ($LASTEXITCODE -ne 0) { throw 'Edition de liens echouee' }
    (Get-FileHash -LiteralPath dist/shadowkraken.elf -Algorithm SHA256).Hash.ToLowerInvariant()+'  shadowkraken.elf' | Set-Content -LiteralPath dist/SHA256SUMS.txt -Encoding ascii
    python tools/build_core.py --compiler $HostCompiler
    if ($LASTEXITCODE -ne 0) { throw 'Compilation du moteur de simulation echouee' }
    $version = [regex]::Match((Get-Content 'src/version.h' -Raw), 'SK_VERSION "([^"]+)"').Groups[1].Value
    Write-Output "ShadowKraken Switcher $version experimental: PS5 ELF and host core built."
} finally { Pop-Location }
