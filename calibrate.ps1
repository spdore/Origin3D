param([switch]$Extract,[switch]$NoRebuild,[int]$Passes=4)
# Only for offline re-estimation from the specific 111.mp4. No player or
# monitoring process calls this script. Use a separate copy for experiments.
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
function Invoke-Stage([string]$File,[string[]]$Parameters=@()) {
  & $File @Parameters
  if ($LASTEXITCODE -ne 0) {throw "Stage failed, $File, $LASTEXITCODE"}
}
if ($Extract -or !(Test-Path -LiteralPath 'work\source.yuv')) {
  $reference=Join-Path $PSScriptRoot '..\input\111.mp4'
  if (!(Test-Path -LiteralPath $reference)) {throw 'Reference for calibration must be ../input/111.mp4'}
  if ((Get-FileHash -Algorithm SHA256 -LiteralPath $reference).Hash -ne '89E82E038615612A9BCDC79C2A75C3096DF7E2672E6FC6AFDAFA103B091A2240'){throw 'The calibration is for a different cut'}
  Invoke-Stage '.\extract.cmd'
}
if ((Get-Item -LiteralPath 'work\source.yuv').Length -ne 4083046848L){throw 'Expected a 3964-frame NV12 reference'}
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss'
$backup=New-Item -ItemType Directory -Path "work\before-calibration-$stamp"
foreach($name in @('palette.h','measured.h','refined.h','optical_keys.h','pulse_keys.h','response_keys.h')){
  Copy-Item -LiteralPath (Join-Path 'src' $name) -Destination $backup.FullName
}
try {
  Invoke-Stage '.\cuts.cmd'
  Invoke-Stage '.\solve.cmd'
  Invoke-Stage '.\optics.cmd'
  # Reset the exposure residual to avoid applying the previous solution twice.
  Set-Content -LiteralPath 'src\response_keys.h' -Encoding ascii -Value 'static constexpr SurfaceGain surfaceGains[]={{0,0,{1,1,1}}};'
  Invoke-Stage '.\build.cmd'
  Invoke-Stage '.\bin\render.exe' @('fit','2','416')
  Copy-Item -LiteralPath 'work\palette.h' -Destination 'src\palette.h'
  Invoke-Stage '.\refit.cmd'
  & .\fit-poses.ps1 -Passes $Passes -Resolution 176 | Tee-Object -FilePath 'reports\fit-summary.txt'
  Invoke-Stage '.\pulse.cmd' | Tee-Object -FilePath 'reports\pulse-final.txt'
  Invoke-Stage '.\illumination.cmd' | Tee-Object -FilePath 'reports\illumination.txt'
  if(!$NoRebuild){
    Invoke-Stage '.\build.cmd'
    Invoke-Stage '.\player.cmd'
  }
} catch {
  Get-ChildItem -LiteralPath $backup.FullName -File | Copy-Item -Destination .\src
  throw
}
Write-Output "Saved prior header files in $($backup.FullName)"

