param([string]$Name='pace-native')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$source="reports\$Name.csv"
$rows=@(Import-Csv -LiteralPath $source)
if ($rows.Count -ne 27253) {throw "Expected 27,253 timed frames in $source"}
$cuts=@(0,90,325,359,462,584,697,804,858,941,1035,1092,1161,1670,1745,1950,2210,2282,2563,2776,2879,3086,3177,3249,3351,3502,3551,3849,3964)
function Get-Percentile([double[]]$Sorted,[double]$Fraction) {
    if(!$Sorted.Length){return -1}
    $index=[int]([math]::Ceiling($Sorted.Length*$Fraction)-1)
    return [math]::Round($Sorted[$index],5)
}
function Get-WindowReport($Chunk,[int]$Start,[int]$Limit) {
    $samples=New-Object 'System.Collections.Generic.List[double]'
    [double]$time=0
    [double]$scale=0
    [double]$area=0
    [double]$maxCpu=0
    [double]$maxLate=0
    [int]$native=0
    [int]$late=0
    [int]$late2=0
    [int]$late3=0
    [int]$over=0
    [int]$cpuOver=0
    $budget=1000.0/165
    foreach($r in $Chunk){
        $gpu=[double]$r.gpu_ms
        $cpu=[double]$r.cpu_submit_ms
        if($gpu -ge 0){$samples.Add($gpu);$time+=$gpu}
        if($gpu -gt $budget){$over++}
        if($cpu -gt $budget){$cpuOver++}
        if([double]$r.scale -gt .9999){$native++}
        $scale+=[double]$r.scale;$area+=([double]$r.scale)*([double]$r.scale)
        $late+=[int]$r.prev_inflight;$late2+=[int]$r.two_back_inflight;$late3+=[int]$r.three_back_inflight
        $maxCpu=[Math]::Max($maxCpu,$cpu)
        $maxLate=[Math]::Max($maxLate,[double]$r.start_lateness_ms)
    }
    $samples.Sort()
    $n=$Chunk.Count
    [pscustomobject]@{
        first=$Start;last=($Limit-1);ticks=$n;gpu_samples=$samples.Count
        native=$native;scale_avg=[math]::Round($scale/$n,6);area_avg=[math]::Round($area/$n,6)
        gpu_mean_ms=[math]::Round($time/[math]::Max(1,$samples.Count),6)
        gpu_p50_ms=(Get-Percentile $samples .5);gpu_p95_ms=(Get-Percentile $samples .95)
        gpu_p99_ms=(Get-Percentile $samples .99);gpu_p999_ms=(Get-Percentile $samples .999)
        gpu_max_ms=(Get-Percentile $samples 1);cpu_max_ms=$maxCpu
        gpu_over_budget=$over;cpu_over_budget=$cpuOver
        one_pending=$late;two_pending=$late2;three_pending=$late3;max_wake_delay_ms=$maxLate
    }
}
$at=0
$sections=for($j=1;$j -lt $cuts.Count;$j++){
    $end=$cuts[$j]
    $first=$at
    while($at -lt $rows.Count -and [double]$rows[$at].source_frame -lt $end){$at++}
    Get-WindowReport ($rows[$first..($at-1)]) ($cuts[$j-1]) $end
}
if($at -ne 27253){throw "Missing times"}
$sections | Export-Csv -NoTypeInformation -Encoding ascii -LiteralPath "reports\$Name-shots.csv"
$whole=Get-WindowReport $rows 0 3964
$whole|Export-Csv -NoTypeInformation -Encoding ascii -LiteralPath "reports\$Name-summary.csv"
$whole|Format-List
$sections|Where-Object { $_.two_pending -gt 0 -or $_.gpu_over_budget -gt 0 } |Format-Table first,ticks,native,gpu_p99_ms,gpu_max_ms,gpu_over_budget,one_pending,two_pending,three_pending

