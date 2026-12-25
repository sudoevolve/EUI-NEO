param([Parameter(Mandatory=$true)][string]$BeforeDir,[Parameter(Mandatory=$true)][string]$AfterDir,[string]$OutputDir='build/ui-performance-comparison')
$ErrorActionPreference='Stop'
$utf8=New-Object Text.UTF8Encoding($false)
New-Item -ItemType Directory -Force $OutputDir|Out-Null
function Median($values){$a=@($values|Sort-Object);if(!$a.Count){return $null};if($a.Count%2){return $a[[int][math]::Floor($a.Count/2)]};return ($a[$a.Count/2-1]+$a[$a.Count/2])/2}
function Runs([string]$folder){
    $records=@(Get-ChildItem -LiteralPath $folder -Filter '*.json'|Where-Object {$_.Name -ne 'environment.json' -and $_.Length -gt 0}|ForEach-Object {
        $b=Get-Content -LiteralPath $_.FullName -Raw|ConvertFrom-Json
        if($b.schema -lt 2 -or ($b.scene -eq 'text_dynamic' -and $b.schema -lt 3)){throw "Comparison requires verified schema 2/3: $($_.Name)"}
        if($b.scene -eq 'text_dynamic' -and $b.backend -eq 'opengl' -and !$b.dynamic_pixels_changed){throw 'Dynamic text pixel oracle failed'}
        [pscustomobject]@{key=(@($b.backend,$b.window,$b.scene,$b.count,$b.width,$b.height,$b.uncached,$b.pace_hz)-join '|');
            backend=$b.backend;window=$b.window;scene=$b.scene;count=$b.count;width=$b.width;height=$b.height;uncached=$b.uncached;pace_hz=$b.pace_hz;
            frames=$b.frames;p50=$b.work_ms.p50;p95=$b.work_ms.p95;p99=$b.work_ms.p99;cpu_ms=1000*$b.cpu_seconds/$b.frames;
            gpu_ms=if($b.gpu_render_ms){$b.gpu_render_ms.p95}else{$null};gpu_percent=if($b.gpu_engine_max_percent){$b.gpu_engine_max_percent.mean}else{$null};
            cpu_percent=$b.cpu_machine_percent;private_mib=$b.private_bytes.max/1MB;working_mib=$b.working_set_bytes.max/1MB;
            gpu_shared_mib=if($b.gpu_shared_bytes){$b.gpu_shared_bytes.max/1MB}else{$null};
            compose=$b.compose_ms.mean;update=$b.update_ms.mean;submit=$b.render_submit_ms.mean;present=$b.present_ms.mean;text_batches=$b.text_batches_per_frame;
            text_upload_bytes=$b.text_batch_upload_bytes_per_frame;
            vk_fence_wait=if($b.vulkan_fence_wait_ms){$b.vulkan_fence_wait_ms.p95}else{$null};
            vk_acquire=if($b.vulkan_acquire_ms){$b.vulkan_acquire_ms.p95}else{$null};
            vk_submit=if($b.vulkan_submit_ms){$b.vulkan_submit_ms.p95}else{$null};
            vk_queue_present=if($b.vulkan_queue_present_ms){$b.vulkan_queue_present_ms.p95}else{$null}}
    })
    $result=@{}
    foreach($g in ($records|Group-Object key)){
        $first=$g.Group[0];$o=[ordered]@{backend=$first.backend;window=$first.window;scene=$first.scene;count=$first.count;width=$first.width;height=$first.height;uncached=$first.uncached;pace_hz=$first.pace_hz;runs=$g.Count}
        foreach($field in @('p50','p95','p99','cpu_ms','gpu_ms','gpu_percent','cpu_percent','private_mib','working_mib','gpu_shared_mib','compose','update','submit','present','text_batches','text_upload_bytes','vk_fence_wait','vk_acquire','vk_submit','vk_queue_present')){
            $values=@($g.Group|ForEach-Object {$_.$field}|Where-Object {$null -ne $_});$o[$field]=Median $values
        }
        $o.p95_min=($g.Group|Measure-Object p95 -Minimum).Minimum;$o.p95_max=($g.Group|Measure-Object p95 -Maximum).Maximum
        $result[$g.Name]=[pscustomobject]$o
    };return $result
}
$before=Runs $BeforeDir;$after=Runs $AfterDir
$comparison=@(foreach($key in @($after.Keys|Sort-Object)){
    if(!$before.ContainsKey($key)){throw "Missing baseline: $key"}
    $b=$before[$key];$a=$after[$key];if($a.runs -ne $b.runs){throw "Unequal repetitions: $key"}
    $o=[ordered]@{backend=$a.backend;window=$a.window;scene=$a.scene;count=$a.count;width=$a.width;height=$a.height;uncached=$a.uncached;pace_hz=$a.pace_hz;runs=$a.runs}
    foreach($field in @('p50','p95','p99','cpu_ms','gpu_ms','gpu_percent','cpu_percent','private_mib','working_mib','gpu_shared_mib','compose','update','submit','present','text_batches','text_upload_bytes','vk_fence_wait','vk_acquire','vk_submit','vk_queue_present','p95_min','p95_max')){$o['before_'+$field]=$b.$field;$o['after_'+$field]=$a.$field}
    $o.p95_improvement_percent=if($b.p95 -gt 0){100*(1-$a.p95/$b.p95)}else{$null}
    $o.cpu_work_improvement_percent=if($b.cpu_ms -gt 0){100*(1-$a.cpu_ms/$b.cpu_ms)}else{$null}
    $o.private_change_mib=$a.private_mib-$b.private_mib
    [pscustomobject]$o
})
$comparison|Export-Csv (Join-Path $OutputDir 'comparison.csv') -NoTypeInformation -Encoding UTF8
[IO.File]::WriteAllText((Join-Path $OutputDir 'comparison.json'),(ConvertTo-Json -InputObject $comparison -Depth 7),$utf8)
'Compared {0} workloads' -f $comparison.Count
