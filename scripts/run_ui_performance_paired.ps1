param([string]$OutputRoot='build/ui-performance-paired',[string]$BeforeRoot='build/perf-before',[string]$AfterBuildPrefix='build-pr130-fix-')
$ErrorActionPreference='Stop'
$cases=@(@('hover',10000,$false),@('rects',10000,$true),@('text_dynamic',1000,$true),@('text_color',5000,$true),@('mixed',5000,$true),@('virtual',10000000,$false),@('recompose',10000,$false),@('input',1000,$false),@('markdown',1000,$false))
$root=(Get-Location).Path
foreach($stage in @('before','after')){New-Item -ItemType Directory -Force "$OutputRoot/$stage"|Out-Null}
for($repeat=1;$repeat -le 3;$repeat++){foreach($case in $cases){foreach($backend in @('glfw-opengl','glfw-vulkan','sdl2-opengl','sdl2-vulkan')){
    $stages=if($repeat%2){@('before','after')}else{@('after','before')}
    foreach($stage in $stages){
        $exe=if($stage -eq 'before'){"$BeforeRoot/$backend/ui_performance_benchmark.exe"}else{"$AfterBuildPrefix$backend/ui_performance_benchmark.exe"}
        $file=[IO.Path]::GetFullPath("$OutputRoot/$stage/$backend-$($case[0])-$($case[1])-r$repeat.json")
        $args=@('--scene',$case[0],'--count',$case[1],'--frames',240,'--seconds',0,'--warmup',30,'--output',('"'+$file+'"'))
        if($case[2]){$args+='--uncached'}
        $p=Start-Process -FilePath (Join-Path $root $exe) -ArgumentList $args -WorkingDirectory $root -WindowStyle Hidden -PassThru
        if(!$p.WaitForExit(240000)){$p.Kill();throw "Pair timed out: $file"};if($p.ExitCode -ne 0){throw "Pair failed: $file"}
        $b=Get-Content -LiteralPath $file -Raw|ConvertFrom-Json
        if($b.frames -ne 240 -or $b.painted_frames -le 0){throw "Invalid paired workload: $file"}
        if($b.scene -eq 'text_dynamic' -and $b.backend -eq 'opengl' -and !$b.dynamic_pixels_changed){throw 'Pixel oracle failed'}
        "r$repeat $backend $($case[0]) $stage P95=$($b.work_ms.p95) CPUms=$(1000*$b.cpu_seconds/$b.frames)"
    }
}}}
