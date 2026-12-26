$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot "delivery\models"
foreach ($entry in (Get-ChildItem -LiteralPath $root -Filter '*.glb')) {
    $source = [System.IO.File]::ReadAllBytes($entry.FullName)
    $total = [BitConverter]::ToUInt32($source,8)
    $n = [BitConverter]::ToUInt32($source,12)
    if ([BitConverter]::ToUInt32($source,0) -ne 0x46546c67 -or
        [BitConverter]::ToUInt32($source,4) -ne 2 -or
        [BitConverter]::ToUInt32($source,16) -ne 0x4e4f534a -or
        $source.Length -ne $total -or $n % 4 -ne 0) { throw 'GLB header' }
    $json = [Text.Encoding]::UTF8.GetString($source,20,$n) | ConvertFrom-Json
    $size = [BitConverter]::ToUInt32($source,20 + $n)
    if ($size -ne $json.buffers[0].byteLength -or $size + $n + 28 -ne $total -or
        [BitConverter]::ToUInt32($source,24 + $n) -ne 0x004e4942) { throw 'GLB length' }
    foreach($access in $json.accessors) {
        $v = $json.bufferViews[$access.bufferView]
        $num = @{'VEC3'=3;'VEC2'=2;'SCALAR'=1}[$access.type]
        if ($v.byteLength -ne $access.count * $num * 4 -or $v.byteOffset + $v.byteLength -gt $size) {throw 'accessor length'}
    }
    foreach ($node in $json.nodes) {
        if ($node.matrix.Count -ne 16 -or $node.mesh -ge $json.meshes.Count) {throw 'node'}
    }
    $done = @{}
    foreach($m in $json.meshes){
        $p=$m.primitives[0]
        $position=$json.accessors[$p.attributes.POSITION]
        $idx=$json.accessors[$p.indices]
        if ($p.material -ge $json.materials.Count -or $position.count -ne $json.accessors[$p.attributes.NORMAL].count) {throw 'attributes'}
        if ($done[$p.indices]) {continue}
        $done[$p.indices]=$true
        $start=28+$n+$json.bufferViews[$idx.bufferView].byteOffset
        for($j=0;$j -lt $idx.count;$j++){
            if([BitConverter]::ToUInt32($source, $start + $j * 4) -ge $position.count) {throw 'index exceeds vertex range'}
        }
    }
    Write-Output "$($entry.Name) OK $($json.nodes.Count) nodes, $($json.meshes.Count) meshes, $($json.accessors.Count) accessors"
}

