param(
    [string[]]$BuildDirs = @('build-perf-glfw-opengl','build-perf-glfw-vulkan','build-perf-sdl2-opengl','build-perf-sdl2-vulkan'),
    [string]$OutputDir = 'build/ui-performance',
    [int]$Repeats = 3,
    [double]$Seconds = 2,
    [int]$Frames = 120,
    [string]$Only = '',
    [switch]$Resume,
    [switch]$IncludeDiagnostics,
    [switch]$OptimizationCheck
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$destination = [IO.Path]::GetFullPath((Join-Path $root $OutputDir))
[IO.Directory]::CreateDirectory($destination) | Out-Null
$utf8 = New-Object Text.UTF8Encoding($false)
$cases = @(
    @{scene='rects';count=1000;uncached=$true}, @{scene='rects';count=10000;uncached=$true}, @{scene='rects';count=50000;uncached=$true},
    @{scene='rects';count=10000},
    @{scene='recompose';count=1000}, @{scene='recompose';count=10000},
    @{scene='idle';count=10000;pace=120},
    @{scene='hover';count=1000}, @{scene='hover';count=10000}, @{scene='hover';count=50000}, @{scene='click';count=10000},
    @{scene='polygon';count=1000;uncached=$true}, @{scene='polygon';count=10000;uncached=$true},
    @{scene='text';count=1000;uncached=$true}, @{scene='text';count=5000;uncached=$true}, @{scene='text';count=10000;uncached=$true},
    @{scene='text_color';count=1000;uncached=$true}, @{scene='text_color';count=5000;uncached=$true}, @{scene='text_dynamic';count=1000;uncached=$true},
    @{scene='mixed';count=1000;uncached=$true}, @{scene='mixed';count=5000;uncached=$true},
    @{scene='grouped';count=1000;uncached=$true}, @{scene='grouped';count=5000;uncached=$true},
    @{scene='virtual';count=1000}, @{scene='virtual';count=100000}, @{scene='virtual';count=10000000}, @{scene='virtual_jump';count=10000000},
    @{scene='list';count=1000}, @{scene='list';count=10000},
    @{scene='markdown';count=100}, @{scene='markdown';count=1000},
    @{scene='drag';count=10000}, @{scene='input';count=1000},
    @{scene='rects';count=10000;uncached=$true;width=1920;height=1080},
    @{scene='virtual';count=10000000;width=1920;height=1080}
)
if($IncludeDiagnostics){$cases+=@(@{scene='empty';count=1;pace=120},@{scene='hover_instant';count=10000})}
if($OptimizationCheck) {
    $cases = @(
        @{scene='input';count=1000}, @{scene='input_local';count=1000},
        @{scene='mixed';count=5000;uncached=$true}, @{scene='text';count=5000;uncached=$true},
        @{scene='virtual_jump';count=10000000}
    )
    foreach($build in $BuildDirs) {
        $probe = Join-Path $root "$build/runtime_optimization_probe.exe"
        & $probe
        if($LASTEXITCODE -ne 0){throw "Rendering probe failed in $build"}
    }
}
if($Only) { $cases = @($cases | Where-Object { $_.scene -match $Only }) }
$meta = [ordered]@{
    schema=1; timestamp=(Get-Date -Format o); commit=(& git -C $root rev-parse HEAD); repeats=$Repeats;seconds=$Seconds;minimum_frames=$Frames
    cpu=@(Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors)
    gpu=@(Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,CurrentRefreshRate)
    os=(Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version,TotalVisibleMemorySize)
    power_scheme=(& powercfg /getactivescheme | Out-String).Trim()
}
[IO.File]::WriteAllText((Join-Path $destination 'environment.json'),($meta|ConvertTo-Json -Depth 8),$utf8)
# Sequential processes prevent one benchmark from competing with another for CPU/GPU.
# Rotate backend order for each repeat to reduce fixed-order thermal bias.
for($repeat=1;$repeat -le $Repeats;$repeat++) {
    for($ci=0;$ci -lt $cases.Count;$ci++) {
        $case=$cases[$ci]
        for($bi=0;$bi -lt $BuildDirs.Count;$bi++) {
            $build=$BuildDirs[($bi+$repeat-1)%$BuildDirs.Count]
            $exe=Join-Path $root "$build/ui_performance_benchmark.exe"
            if(!(Test-Path -LiteralPath $exe)) {throw "Missing benchmark executable: $exe"}
            $label=Split-Path $build -Leaf
            $w=1280;$h=720;$pace=0
            if($case.width){$w=$case.width;$h=$case.height}; if($case.pace){$pace=$case.pace}
            $cache=if($case.uncached){'raw'}else{'retained'}
            $file=Join-Path $destination "$label-$($case.scene)-$($case.count)-${w}x${h}-$cache-r$repeat.json"
            if($Resume -and (Test-Path -LiteralPath $file)) {continue}
            $temporary="$file.partial"
            $arguments=@('--scene',$case.scene,'--count',$case.count,'--frames',$Frames,'--warmup',30,'--seconds',$Seconds,'--width',$w,'--height',$h,'--pace',$pace,'--output',('"'+$temporary+'"'))
            if($case.uncached){$arguments+='--uncached'}
            $p=Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -WindowStyle Hidden -WorkingDirectory $root
            if(!$p.WaitForExit(240000)) {$p.Kill();throw "Timed out: $file"}
            if($p.ExitCode -ne 0){throw "Benchmark failed ($($p.ExitCode)): $file"}
            $result=Get-Content -LiteralPath $temporary -Raw | ConvertFrom-Json
            if($result.schema -notin @(2,3,4)){throw "Unexpected benchmark schema: $file"}
            if($case.scene -eq 'text_dynamic' -and $result.schema -lt 3){throw "Dynamic text requires schema 3: $file"}
            if($case.scene -eq 'text_dynamic' -and $result.backend -eq 'opengl' -and !$result.dynamic_pixels_changed){throw "Dynamic glyph pixels did not change: $file"}
            if($result.frames -lt $Frames -or $result.elapsed_ms -lt $Seconds*1000){throw "Insufficient samples: $file"}
            if($case.uncached -and $case.scene -eq 'rects' -and $result.rect_draws_per_frame -lt $case.count*.99){throw "Raw rectangle case hit a cache: $file"}
            if($case.scene -match '^(click|virtual|list|markdown)$' -and $result.callbacks -eq 0){throw "Input did not reach its target: $file"}
            if($case.scene -in @('input','input_local') -and $result.input_bytes -le 9){throw "Text input did not reach its target: $file"}
            if($OptimizationCheck) {
                if($result.schema -ne 4){throw "Optimization checks require schema 4"}
                if($case.scene -eq 'mixed' -and ($result.mixed_rects_per_frame -lt 4900 -or $result.text_batches_per_frame -gt 100)){
                    throw "Lost ordered mixed batches in $file"
                }
                if($case.scene -in @('mixed','text')) {
                    $expected = ($result.text_vertices_per_frame / 6 + $result.mixed_rects_per_frame) * 80
                    if($result.text_vertices_per_frame -lt 30000 -or [math]::Abs($result.text_batch_upload_bytes_per_frame - $expected) -gt 1){
                        throw "Unexpected glyph upload in $file"
                    }
                }
                if($result.backend -eq 'vulkan' -and $result.vulkan_fence_wait_ms.n -ne $result.painted_frames){
                    throw "Missing Vulkan frame timing in $file"
                }
            }
            if($case.scene -eq 'input' -and $result.painted_frames -eq 0){throw "Text input was not painted: $file"}
            if($case.scene -notin @('idle','empty') -and $result.painted_frames -eq 0){throw "Active scene was not painted: $file"}
            if($case.scene -eq 'drag' -and [math]::Abs($result.slider_value-.5) -lt .00001){throw "Slider did not move: $file"}
            Move-Item -LiteralPath $temporary -Destination $file -Force
            '{0}/{1} r{2} {3} {4} n={5} {6} p50={7:F2} p95={8:F2}ms private={9:F1}MiB' -f ($ci+1),$cases.Count,$repeat,$label,$case.scene,$case.count,$cache,$result.work_ms.p50,$result.work_ms.p95,($result.private_bytes.max/1MB)
        }
    }
}
