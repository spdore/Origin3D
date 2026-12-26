$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$rows=New-Object 'System.Collections.Generic.List[string]'
$rows.Add('#pragma once')
$rows.Add('static constexpr RefinedPose refined[]={')
$last=-1
$curves=@{}
$invariant=[Globalization.CultureInfo]::InvariantCulture
$stationary=@(325,462,584,697,804,858,941,1035)
$continuations=@{1221=1161;1240=1161;1322=1161;1395=1161;2081=1950;2440=2282}
foreach($file in (Get-ChildItem -Path work -Filter 'pose-*.part' -File | Sort-Object { [int]($_.BaseName.Substring(5)) })) {
 foreach($row in (Get-Content -LiteralPath $file.FullName)){
    if ($row -match '^\{(\d+),(\d+),\{\{([-0-9f.,]+)\}\}\},$'){
      if([int]$Matches[1] -le $last){throw "Overlapping keys in $file"}
      if(($Matches[3].Split(',').Length -ne 19)){throw "Pose size in $file"}
      $last=[int]$Matches[1]
      $clip=[int]$Matches[2]
      $shot=if($continuations.ContainsKey($clip)){$continuations[$clip]}else{$clip}
      $values=$Matches[3].Split(',')[0..17]
      $pose=[double[]]::new(18)
      for($k=0;$k -lt 18;$k++){$pose[$k]=[double]::Parse($values[$k].TrimEnd('f'),$invariant)}
      if(!$curves.ContainsKey($shot)){$curves[$shot]=[Collections.Generic.List[object]]::new()}
      $curves[$shot].Add([pscustomobject]@{f=$last;pose=$pose})
    } elseif ($row.Trim()) { throw "Invalid pose data in $file" }
 }
}
if($last -lt 0){throw "No calibration keys"}
foreach($shot in ($curves.Keys|Sort-Object)){
  $entries=$curves[$shot]
  $smoothing=if($stationary -contains $shot){100000}elseif($shot -eq 2879){2.43}elseif($shot -eq 1161){7.6}else{5.7}
  for($i=0;$i -lt $entries.Count;$i++){
    $e=$entries[$i]
    $sum=[double[]]::new(18)
    $total=0.0
    foreach($q in $entries){
      $dt=($e.f-$q.f)/$smoothing
      if([Math]::Abs($dt) -gt 3.0){continue}
      $weight=[Math]::Exp(-$dt*$dt)
      if($stationary -contains $shot){$weight=1.0}
      $total+=$weight
      for($k=0;$k -lt 18;$k++){$sum[$k]+=$q.pose[$k]*$weight}
    }
    $datum='{'+$e.f+','+$shot+',{{'
    for($k=0;$k -lt 18;$k++){
      $value=$sum[$k]/$total
      if($shot -eq 1950 -and $k -lt 7 -and $e.f -gt 2050){
         $value*=[Math]::Max(0.0,[Math]::Min(1.0,(2085-$e.f)/35.0))
      }
      $datum+=$value.ToString('F6',$invariant)+'f,'
    }
    $rows.Add($datum+'}}},')
  }
}
$rows.Add('};')
Set-Content -LiteralPath .\src\refined.h -Value $rows -Encoding ascii
Write-Output ("Serialised {0} calibration keys" -f ($rows.Count-3))
