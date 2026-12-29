[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$OutDirectory,
    [ValidateSet('Footing','Plot','Traverse','Suspension','Listening','Expedition','Walk','BookChecks')]
    [string[]]$Case = @('Footing','Plot','Traverse','Suspension','Listening','Expedition','Walk','BookChecks'),
    [switch]$Contacts
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$World = Join-Path $Root 'Source/Medznik/World'
$Maps = Join-Path $Root 'Content/Survey/Land'
$Output = [IO.Path]::GetFullPath($OutDirectory)
if (Test-Path -LiteralPath $Output) { throw 'Choose a new, empty build location.' }
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $Locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (-not (Test-Path -LiteralPath $Locator)) { throw 'Use an x64 Visual Studio developer shell.' }
    $VS = & $Locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $VS) { throw 'The x64 MSVC toolchain is missing.' }
    $Tools = Join-Path $VS 'Common7/Tools/Launch-VsDevShell.ps1'
    & $Tools -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
}
[IO.Directory]::CreateDirectory($Output) | Out-Null
Push-Location -LiteralPath $Output
try {
    $Flags = @('/nologo','/std:c++20','/EHsc','/utf-8','/permissive-','/W4','/WX','/O2',"/I$World")
    $Units = @(Get-ChildItem -LiteralPath $World -File -Filter '*.cpp' | Sort-Object Name)
    & cl.exe @Flags /c $Units.FullName
    if ($LASTEXITCODE) { throw 'World compilation failed.' }
    $Objects = @($Units | ForEach-Object { "$($_.BaseName).obj" })
    foreach ($Target in $Case) {
        Write-Output "Running $Target"
        $Executable = Join-Path $Output "$Target.exe"
        $Extra = @()
        if ($Target -eq 'BookChecks') {
            $Extra = @("/I$Root/Source/Medznik",'user32.lib')
        }
        & cl.exe @Flags (Join-Path $PSScriptRoot "$Target.cpp") "/FoCheck$Target.obj" "/Fe$Executable" @Objects @Extra
        if ($LASTEXITCODE -or -not (Test-Path -LiteralPath $Executable)) { throw "Cannot link $Target." }
        $Parameters = @($Maps)
        if ($Contacts -and $Target -eq 'Footing') { $Parameters += '--contacts' }
        if ($Target -eq 'BookChecks') { $Parameters += (Join-Path $Output 'Profiles') }
        & $Executable @Parameters
        if ($LASTEXITCODE) { throw "$Target failed." }
    }
} finally {
    Pop-Location
}
