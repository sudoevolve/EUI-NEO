param([string]$InputDir='build/ui-performance',[string]$OutputDir='build/ui-performance-summary')
$ErrorActionPreference='Stop'
$utf8=New-Object Text.UTF8Encoding($false)
New-Item -ItemType Directory -Force $OutputDir | Out-Null
$rows=@(Get-ChildItem -LiteralPath $InputDir -Filter '*.json' | Where-Object {$_.Name -ne 'environment.json' -and $_.Length -gt 0} | ForEach-Object {
    $b=Get-Content -LiteralPath $_.FullName -Raw | ConvertFrom-Json
    if($b.schema -lt 2){throw "Unsupported benchmark schema: $($_.Name)"}
    if($b.scene -eq 'text_dynamic' -and $b.schema -lt 3){throw "Dynamic text requires a verified schema 3 run: $($_.Name)"}
    $raw=@($b.raw_frame_ms)
    [pscustomobject][ordered]@{
        file=$_.Name;backend=$b.backend;window=$b.window;scene=$b.scene;count=$b.count;width=$b.width;height=$b.height;uncached=$b.uncached;pace_hz=$b.pace_hz
        frames=$b.frames;elapsed_ms=$b.elapsed_ms;p50_ms=$b.work_ms.p50;p95_ms=$b.work_ms.p95;p99_ms=$b.work_ms.p99;max_ms=$b.work_ms.max
        over_8_33_pct=100*@($raw|Where-Object {$_[4] -gt (1000/120)}).Count/$b.frames
        over_16_67_pct=100*@($raw|Where-Object {$_[4] -gt (1000/60)}).Count/$b.frames
        compose_ms=$b.compose_ms.mean;update_ms=$b.update_ms.mean;render_ms=$b.render_submit_ms.mean;present_ms=$b.present_ms.mean
        gpu_p50_ms=if($b.gpu_render_ms){$b.gpu_render_ms.p50}else{$null}
        gpu_p95_ms=if($b.gpu_render_ms){$b.gpu_render_ms.p95}else{$null}
        gpu_engine_mean_pct=if($b.gpu_engine_max_percent){$b.gpu_engine_max_percent.mean}else{$null}
        gpu_samples=if($b.gpu_engine_max_percent){$b.gpu_engine_max_percent.n}else{0}
        cpu_machine_pct=$b.cpu_machine_percent;cpu_one_core_pct=$b.cpu_one_core_percent
        private_peak_mib=$b.private_bytes.max/1MB;working_peak_mib=$b.working_set_bytes.max/1MB
        gpu_dedicated_peak_mib=if($b.gpu_dedicated_bytes){$b.gpu_dedicated_bytes.max/1MB}else{$null}
        gpu_shared_peak_mib=if($b.gpu_shared_bytes){$b.gpu_shared_bytes.max/1MB}else{$null}
        cold_compose_ms=$b.cold_compose_ms;first_frame_ms=$b.first_frame_ms;nodes=$b.nodes;rows=$b.rows;callbacks=$b.callbacks
        painted_frames=$b.painted_frames;composed_frames=$b.composed_frames;text_batches=$b.text_batches_per_frame;text_draws=$b.text_draws_per_frame
        rect_draws=$b.rect_draws_per_frame;polygon_draws=$b.polygon_draws_per_frame;layer_hits=$b.layer_hits_per_frame;layer_rebuilds=$b.layer_rebuilds_per_frame
    }
})
$rows | Export-Csv -LiteralPath (Join-Path $OutputDir 'runs.csv') -NoTypeInformation -Encoding UTF8
function Median($values){$a=@($values|Where-Object {$null -ne $_}|Sort-Object);if(!$a.Count){return $null};if($a.Count%2){$a[[int][math]::Floor($a.Count/2)]}else{($a[$a.Count/2-1]+$a[$a.Count/2])/2}}
$fields=@('p50_ms','p95_ms','p99_ms','max_ms','over_8_33_pct','over_16_67_pct','compose_ms','update_ms','render_ms','present_ms','gpu_p50_ms','gpu_p95_ms','gpu_engine_mean_pct','cpu_machine_pct','cpu_one_core_pct','private_peak_mib','working_peak_mib','gpu_dedicated_peak_mib','gpu_shared_peak_mib','cold_compose_ms','first_frame_ms','nodes','rows','text_batches','text_draws','rect_draws','polygon_draws','layer_hits','layer_rebuilds')
$groups=@($rows | Group-Object backend,window,scene,count,width,height,uncached,pace_hz | ForEach-Object {
    $g=$_.Group;$b=$g[0];$o=[ordered]@{backend=$b.backend;window=$b.window;scene=$b.scene;count=$b.count;width=$b.width;height=$b.height;uncached=$b.uncached;pace_hz=$b.pace_hz;runs=$g.Count;frames=($g|Measure-Object frames -Sum).Sum}
    foreach($f in $fields){$o[$f]=Median @($g|ForEach-Object {$_.$f})}
    $o.p95_min_ms=($g|Measure-Object p95_ms -Minimum).Minimum;$o.p95_max_ms=($g|Measure-Object p95_ms -Maximum).Maximum
    [pscustomobject]$o
})
$groups | Export-Csv -LiteralPath (Join-Path $OutputDir 'summary.csv') -NoTypeInformation -Encoding UTF8
[IO.File]::WriteAllText((Join-Path $OutputDir 'summary.json'),(ConvertTo-Json -InputObject $groups -Depth 8),$utf8)
Copy-Item -LiteralPath (Join-Path $InputDir 'environment.json') -Destination (Join-Path $OutputDir 'environment.json') -Force
'{0} runs / {1} groups / {2} measured frames' -f $rows.Count,$groups.Count,($rows|Measure-Object frames -Sum).Sum
