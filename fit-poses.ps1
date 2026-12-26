param([int]$Passes=4,[int]$Resolution=176,[int[]]$Only=@())
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$shots=@(
    @(90,325,8),
    @(325,359,5),
    @(359,462,6),
    @(462,584,9),
    @(584,697,10),
    @(697,804,7),
    @(804,858,8),
    @(858,941,5),
    @(941,1035,9),
    @(1035,1092,5),
    @(1092,1161,5),
    @(1161,1221,4),
    @(1221,1240,3),
    @(1240,1322,5),
    @(1322,1395,4),
    @(1395,1670,7),
    @(1745,1950,7),
    @(1950,2081,6),
    @(2081,2210,6),
    @(2282,2440,5),
    @(2440,2563,6),
    @(2563,2776,7),
    @(2776,2879,4),
    @(2879,3086,2),
    @(3086,3177,5),
    @(3249,3351,3),
    @(3351,3502,5)
)
if (!(Test-Path -LiteralPath '.\work\source.yuv')) {throw 'Run extract.cmd first'}
if (!(Test-Path -LiteralPath '.\bin\refit.exe')) {throw 'Build refit.cmd first'}
foreach($shot in $shots) {
   $begin,$end,$step=$shot
   if ($Only.Count -and $Only -notcontains $begin){continue}
   $report=".\reports\fit-$begin.txt"
   & .\bin\refit.exe $begin $end $step $Passes $Resolution | Tee-Object -FilePath $report | Select-Object -Last 1
   if ($LASTEXITCODE -ne 0){throw "Registration failed at $begin"}
}
foreach($shot in $shots){
   $begin=$shot[0]
   if(!(Test-Path -LiteralPath ".\work\pose-$begin.part")){throw "Missing range $begin"}
}
& .\combine.ps1

