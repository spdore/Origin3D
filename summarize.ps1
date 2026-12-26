param([string]$File='reports\full-final.csv')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$data=@(Import-Csv -LiteralPath $File)
if($data.Count -ne 3964){throw 'Expected 3964 rows'}
$cuts=@(0,90,325,359,462,584,697,804,858,941,1035,1092,1161,1670,1745,1950,2210,2282,2563,2776,2879,3086,3177,3249,3351,3502,3551,3849,3964)
$names=@('黑场','涩谷仰望','信号灯','穿越路口','俯视斑马线','站口','绿车厢','忠犬广场','铜像近景','罐与台座','罐体倾倒','鸽群','街头突变与列车','过场一','楼群全景','抬手','过场二','怪兽转身','对峙','交锋','角力','玻璃幕墙','过场三','近身缠斗','翻摔','黑场','片尾标志','尾黑')
$story=New-Object 'System.Collections.Generic.List[object]'
function Measure-Segment($rows,[string]$name){
    [long]$pixels=0;[long]$same=0
    [double]$ssim=0;[double]$absolute=0;[double]$square=0
    $triangles=0;$draws=0;$count=0
    foreach($r in $rows){
        $area=[long]$r.pixels
        if($area -ne (1104*622-90*(176+154))){ throw "Unexpected watermark mask at $($r.frame)" }
        $pixels+=$area;$same+=[long]$r.exact_RGB;$ssim+=[double]$r.SSIM_Y_8x8
        $absolute+=[double]$r.meanRGB_error*$area
        $square+=[double]$r.RGB_MSE*$area
        $triangles=[Math]::Max($triangles,[int]$r.triangles)
        $draws=[Math]::Max($draws,[int]$r.draws)
        $count++
    }
    [pscustomobject]@{
      name=$name;first=[int]$rows[0].frame;last=[int]$rows[-1].frame;frames=$count
      compared=$pixels;identical=$same;exact_percent=[math]::Round(100*$same/$pixels,6)
      mae=[math]::Round($absolute/$pixels,5);ssim=[math]::Round($ssim/$count,6)
      psnr=[math]::Round(10*[math]::Log10(65025.0/[math]::Max(0.0000001,($square/$pixels))),4)
      max_triangles=$triangles;max_draws=$draws
    }
}
for($i=0;$i -lt $data.Count;$i++){if([int]$data[$i].frame -ne $i){throw "Lost frame $i"}}
$shots=for($j=0;$j -lt $names.Count;$j++){
    $rows=$data[($cuts[$j])..($cuts[$j+1]-1)]
    if(@(0,1670,2210,3177,3502,3551,3849) -notcontains $cuts[$j]){$story.AddRange([object[]]$rows)}
    Measure-Segment $rows $names[$j]
}
$shots |Export-Csv -NoTypeInformation -Encoding utf8 -LiteralPath reports\shots.csv
$summary=@((Measure-Segment $data '全片'),(Measure-Segment ($story.ToArray()) '叙事镜头'))
$summary|Export-Csv -NoTypeInformation -Encoding utf8 -LiteralPath reports\summary.csv
$summary |Format-List

