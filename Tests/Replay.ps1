[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Windows,
    [Parameter(Mandatory)][string]$Output,
    [Parameter(Mandatory)]
    [ValidateSet('Menus','Arrive','Basic','SaveAtA','ContinueA','Rescue','Alternative',
                 'Full','Winter','Afterword','Rushes','Flurries')]
    [string]$Trial,
    [string]$Previous,
    [ValidateSet('None','Zeroed','Empty')][string]$InterruptedWrite='None',
    [ValidateSet('sk','en')][string]$Language='sk',
    [ValidateSet('dx11','dx12')][string]$Renderer='dx12',
    [ValidateSet('Contacts','Frames','Timing')][string]$Capture='Contacts',
    [ValidateRange(640,3840)][int]$Width=1024,
    [ValidateRange(480,2160)][int]$Height=576,
    [ValidateRange(0,3)][int]$Quality=1,
    [switch]$LargeText,
    [switch]$Audio
)

$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Windows).Path
$Exe=Join-Path $Root 'Medznik.exe'
$Target=[IO.Path]::GetFullPath($Output)
if (-not (Test-Path -LiteralPath $Exe -PathType Leaf)) { throw 'Use the extracted Windows folder.' }
if (Test-Path -LiteralPath $Target) { throw 'Use a new output directory.' }
if ($Target.StartsWith($Root.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Keep test data outside the game.'
}
$Restore=$Trial -in @('ContinueA','Winter','Afterword','Flurries')
$Movie=$Trial -in @('Rushes','Flurries')
if ($Restore -and -not $Previous) { throw 'Supply the previous successful trial output.' }
if (-not $Restore -and $Previous) { throw 'Start this trial with a clean save.' }
if ($InterruptedWrite -ne 'None' -and $Trial -ne 'ContinueA') {
    throw 'Only the continuation trial accepts a simulated interrupted write.'
}
if ($Movie -and $Capture -eq 'Frames') {
    $Space=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($Target)).AvailableFreeSpace
    $MaxFrames=if($Trial -eq 'Rushes'){1800}else{320}
    if ($Space -lt [int64]$Width*$Height*4*$MaxFrames+1GB) { throw 'Reserve space for PNGs or request Contacts.' }
}
$Profile=Join-Path $Target 'Profile'
$Proof=Join-Path $Profile "Saved/SurveyProof/$Trial"
[IO.Directory]::CreateDirectory($Profile)|Out-Null
if ($Restore) {
    $Prior=Join-Path (Resolve-Path -LiteralPath $Previous).Path 'Profile/Saved'
    $Reports=@(Get-ChildItem (Join-Path $Prior 'SurveyProof') -File -Recurse -Filter Result.txt)
    if ($Reports.Count -ne 1 -or (Get-Content $Reports[0].FullName -First 1) -ne 'result PASS') {
        throw 'Prior proof did not complete successfully.'
    }
    $Destination=[IO.Directory]::CreateDirectory((Join-Path $Profile 'Saved/Fieldbook')).FullName
    $InterruptedSlot=$null
    if ($InterruptedWrite -ne 'None') {
        # Create a synthetic failed newest page only in this fresh test output.
        # The source profile is opened read-only, before and after the replay.
        if ($Reports[0].Directory.Name -ne 'SaveAtA') { throw 'Use an earlier SaveAtA trial.' }
        $Snapshots=@{}
        $Revisions=@{}
        foreach ($Slot in 'North.sav','South.sav') {
            $Path=Join-Path $Prior "Fieldbook/$Slot"
            $Bytes=[IO.File]::ReadAllBytes($Path)
            if ($Bytes.Length -ne 162 -or [Text.Encoding]::ASCII.GetString($Bytes,0,7) -ne 'MEDZNIK') {
                throw 'Expected a pair of format 1 game pages.'
            }
            $Snapshots[$Slot]=(Get-FileHash -LiteralPath $Path).Hash
            $Revisions[$Slot]=[BitConverter]::ToUInt64($Bytes,10)
        }
        if ([Math]::Abs([long]$Revisions['North.sav']-[long]$Revisions['South.sav']) -ne 1) {
            throw 'The test requires two consecutive revisions.'
        }
        $InterruptedSlot=if ($Revisions['North.sav'] -gt $Revisions['South.sav']) {
            'North.sav'
        } else { 'South.sav' }
    }
    foreach($Slot in 'North.sav','South.sav') {
        $From=Join-Path $Prior "Fieldbook/$Slot"
        $Into=Join-Path $Destination $Slot
        if ($Slot -eq $InterruptedSlot) {
            $Size=if ($InterruptedWrite -eq 'Zeroed') {162} else {0}
            $Stream=[IO.File]::Open($Into,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
            try {
                $Stream.Write([byte[]]::new($Size),0,$Size)
                $Stream.Flush($true)
            } finally { $Stream.Dispose() }
            $Data=[IO.File]::ReadAllBytes($Into)
            if ($Data.Length -ne $Size -or ($Data | Where-Object { $_ -ne 0 })) {
                throw 'Check the synthetic page.'
            }
            continue
        }
        [IO.File]::Copy($From,$Into,$false)
        if ((Get-FileHash $From).Hash -ne (Get-FileHash $Into).Hash) { throw 'Save copy changed.' }
    }
}
$Flags=@('-windowed','-RenderOffscreen','-Unattended','-NoCrashReports','-NoAnalytics',
    '-NoSound','-NoSplash','-NoP4','-NoTrace','-NoScreenMessages','-CoreLimit=6',
    "-ResX=$Width","-ResY=$Height","-$Renderer","-FieldRehearsal=$Trial",
    "-FieldQuality=$Quality",('-UserDir="'+$Profile+'"'))
if($Language -eq 'en') { $Flags+='-FieldEnglish' }
if($LargeText) { $Flags+='-FieldLargeText' }
if($Audio -or $Movie) { $Flags+='-FieldAudioProof' }
if($Movie -and $Capture -ne 'Frames') { $Flags+="-Field$Capture" }

$Process=Start-Process -FilePath $Exe -ArgumentList $Flags -WorkingDirectory $Root `
    -WindowStyle Hidden -PassThru -Wait
if ($Process.ExitCode -ne 0) { throw "Launcher returned $($Process.ExitCode)." }
$Report=Get-Content -LiteralPath (Join-Path $Proof 'Result.txt') -Encoding utf8
$Report
foreach($Field in @('result PASS',"width $Width","height $Height","language $Language","quality $Quality")) {
    if($Field -notin $Report) { throw "Proof is missing $Field." }
}
$Pictures=@(Get-ChildItem -LiteralPath $Proof -Filter '*.png' -File)
if ("exposures $($Pictures.Count)" -notin $Report) { throw 'Exposure count mismatch.' }
foreach ($Photo in $Pictures) {
    $Bytes=[IO.File]::ReadAllBytes($Photo.FullName)
    if($Bytes.Length -lt 4096 -or $Bytes[0] -ne 137 -or $Bytes[1] -ne 80 -or
       256*$Bytes[18]+$Bytes[19] -ne $Width -or 256*$Bytes[22]+$Bytes[23] -ne $Height) {
        throw "Unexpected frame $($Photo.Name)"
    }
}
if ($Movie -and $Capture -eq 'Frames' -and "movie_frames $($Pictures.Count)" -notin $Report) {
    throw 'Incomplete take.'
}
if (($Audio -or $Movie) -and (Get-Item (Join-Path $Proof 'Field.s16le')).Length -lt 8192) {
    throw 'Missing game sound.'
}
if ($InterruptedWrite -ne 'None') {
    if ('restored 1' -notin $Report -or 'verdict 1' -notin $Report) {
        throw 'Recovery did not reach the expected outcome.'
    }
    foreach ($Slot in 'North.sav','South.sav') {
        $Original=Join-Path $Prior "Fieldbook/$Slot"
        if ((Get-FileHash -LiteralPath $Original).Hash -ne $Snapshots[$Slot]) {
            throw 'Source profile changed.'
        }
        $Page=[IO.File]::ReadAllBytes((Join-Path $Destination $Slot))
        if ($Page.Length -ne 162 -or [Text.Encoding]::ASCII.GetString($Page,0,7) -ne 'MEDZNIK' -or
            [BitConverter]::ToUInt64($Page,10) -le $Revisions[$Slot]) {
            throw 'A recovered page did not advance.'
        }
    }
    "recovery $InterruptedWrite"
}
