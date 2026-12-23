$painterSaveCounts = Get-PainterSaveCounts $run

# This verifies a bounded public-page material and capture-lifetime fixture.
# Retained images are data; no artifact is executed by the verifier.
$previewBackingZeros=@('positive_time_updates','level_updates','player_updates','scene_updates','gameplay_weapon_updates','private_game_saves')
$previewBackingStates=@('default','rgb','partial','zero')
$previewBackingInputs=[Collections.Generic.List[string]]::new()
$previewBackingSummaryPath=Join-Path $captures 'stage-preview-background-colour-consumer-summary.json'
$previewBackingMainPath=Join-Path $captures 'stage-preview-background-colour-main.csv'
$previewBackingLifetimePath=Join-Path $captures 'stage-preview-background-lifetime.csv'
foreach($path in @($previewBackingSummaryPath,$previewBackingMainPath,$previewBackingLifetimePath,(Join-Path $run 'run.log'),(Join-Path $run 'run.err'))) {
    if(!(Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Preview backing required evidence missing' }; $previewBackingInputs.Add($path)
}
if(@(Get-ChildItem -LiteralPath $captures -Filter 'stage-preview-background-failure-*').Count) { throw 'Preview backing source-hypothesis failure artifacts remain' }
$previewBackingSummary=Get-Content -LiteralPath $previewBackingSummaryPath -Raw|ConvertFrom-Json
$previewBackingMain=@(Import-Csv -LiteralPath $previewBackingMainPath)
$previewBackingLifetime=@(Import-Csv -LiteralPath $previewBackingLifetimePath)
$previewBackingCounts=[ordered]@{readbacks=68;csv_rows=26;main_rows=16;lifetime_rows=10;crops=16;crop_width=64;crop_height=32;crop_pixels=32768;ppm_bytes=98512;roi_pixels=2048;roi_observations=25;roi_pixel_checks=51200;repeat_checks=26;raw_references=8;controls=8;full_page_lifetime_checks=9;weapon_transition_nonoracle_checks=1;explicit_stage_pushes=9;back_weapon_proceed_routes=1;tap_gestures=22;local_menu_updates=65;gamepad_polls=85;keyboard_polls=85;mouse_polls=85;input_polls=255;calibration_pixel_checks=2176}
Assert-PainterKeys $previewBackingSummary (@($previewBackingCounts.Keys)+$previewBackingZeros+@('scope','control_discriminating_pixels')) 'shared'
foreach($key in $previewBackingCounts.Keys) { Assert-PainterInteger $previewBackingSummary $key $previewBackingCounts[$key] }
foreach($key in $previewBackingZeros) { Assert-PainterInteger $previewBackingSummary $key 0 }
$previewBackingControlPixels=$previewBackingSummary.control_discriminating_pixels
if(($previewBackingControlPixels-isnot[int] -and $previewBackingControlPixels-isnot[long]) -or $previewBackingControlPixels-le0 -or $previewBackingControlPixels-gt16384 -or $previewBackingSummary.scope-cne'captured-preview-backing-two-underlays') { throw 'Preview backing scope or observed control support differs' }
Assert-PainterCsvColumns $previewBackingMain @('state','context','readiness','raw_rgba_match','repeat_match','locality_match','frozen_resources_plan_rng','controls','control_pixels','scope') 16 'main'
$previewBackingSumPixels=0L; $previewBackingSumControls=0L
for($i=0;$i-lt16;++$i) {
    $row=$previewBackingMain[$i]; $state=$previewBackingStates[[int][Math]::Floor($i/4)]
    $context=if(($i%4)-lt2){'crossfeed'}else{'random'}; $readiness=if(($i%2)-eq0){'browse'}else{'locked'}
    $controls=if($context-ceq'random'){0}elseif($state-ceq'default'){1}elseif($state-ceq'partial'){2}elseif($state-ceq'zero'){1}else{0}
    Assert-PainterFlags $row @('raw_rgba_match','repeat_match','locality_match','frozen_resources_plan_rng')
    $pixels=Get-PainterCsvInteger $row 'control_pixels'
    if($row.state-cne$state -or $row.context-cne$context -or $row.readiness-cne$readiness -or $row.scope-cne'actual-page-backing-underlay-roi' -or (Get-PainterCsvInteger $row 'controls')-ne$controls -or $pixels-gt$controls*2048 -or ($controls-gt0 -and $pixels-le0)) { throw 'Preview primary palette/context/readiness/control evidence differs' }
    $previewBackingSumPixels+=$pixels; $previewBackingSumControls+=$controls
}
if($previewBackingSumPixels-ne$previewBackingControlPixels -or $previewBackingSumControls-ne8) { throw 'Preview backing observed controls do not reconcile' }
Assert-PainterCsvColumns $previewBackingLifetime @('state','source_token','captured_token','context','readiness','repeat_match','raw_rgba_match','full_page_guard','frozen_resources_plan_rng','scope') 10 'lifetime'
$previewBackingLifeStates=@('authored-open','source-edited-retained','cycled-random-retained','random-locked-retained','locked-arrow-ignored','random-unlocked-retained','cycled-crossfeed-retained','crossfeed-locked-retained','back-to-weapon','weapon-proceed-reopened')
$previewBackingLifeContexts=@('crossfeed','crossfeed','random','random','random','random','crossfeed','crossfeed','weapon','crossfeed')
$previewBackingLifeReadiness=@('browse','browse','browse','locked','locked','browse','browse','locked','not-stage-page','browse')
for($i=0;$i-lt10;++$i) {
    $row=$previewBackingLifetime[$i]; $source=if($i-eq0){'121827EE'}else{'2060C080'}
    $captured=if($i-eq8){'not-stage-page'}elseif($i-eq9){'2060C080'}else{'121827EE'}
    $raw=if($i-eq8){'not-run-weapon-transition'}else{'true'}
    $guard=if($i-eq8){'page-changed'}elseif($i-eq9){'exact-fresh-partial'}else{'exact-captured-authored'}
    Assert-PainterFlags $row @('repeat_match','frozen_resources_plan_rng')
    if($row.state-cne$previewBackingLifeStates[$i] -or $row.source_token-cne$source -or $row.captured_token-cne$captured -or $row.context-cne$previewBackingLifeContexts[$i] -or $row.readiness-cne$previewBackingLifeReadiness[$i] -or $row.raw_rgba_match-cne$raw -or $row.full_page_guard-cne$guard -or $row.scope-cne'captured-next-screen-lifetime') { throw 'Preview actual capture/reopen/Weapon nonoracle evidence differs' }
}
$previewBackingPlan=@(foreach($state in $previewBackingStates) { foreach($context in @('crossfeed','random')) { foreach($readiness in @('browse','locked')) {
    [ordered]@{name="stage-preview-background-colour-$state-$context-$readiness.ppm";scope="$context-$readiness-captured-preview-backing-material-ROI";width=64;height=32}
} } })
$previewBackingPpms=@(Get-ChildItem -LiteralPath $captures -Filter 'stage-preview-background-colour-*.ppm' -File)
if($previewBackingPpms.Count-ne16 -or (($previewBackingPpms.Name|Sort-Object)-join'|')-cne(($previewBackingPlan.name|Sort-Object)-join'|')) { throw 'Preview backing exact sixteen-crop PPM inventory differs' }
$previewBackingPpmEvidence=@(foreach($crop in $previewBackingPlan) {
    $path=Join-Path $captures $crop.name; $bytes=[IO.File]::ReadAllBytes($path); $header=[Text.Encoding]::ASCII.GetBytes("P6`n64 32`n255`n")
    Assert-PainterPpm -Bytes $bytes -Header $header
    $rgb=[byte[]]::new(6144); [Array]::Copy($bytes,13,$rgb,0,6144); $previewBackingInputs.Add($path)
    [ordered]@{name=$crop.name;scope=$crop.scope;width=64;height=32;header_bytes=13;bytes=6157;sha256=(Get-PainterSha256 $bytes);rgb_payload_sha256=(Get-PainterSha256 $rgb)}
})
if(($previewBackingPpmEvidence.bytes|Measure-Object -Sum).Sum-ne98512) { throw 'Preview backing total native P6 bytes differ' }
if(($painterSaveCounts.calls + $painterSaveCounts.successes) -or @(Get-Content -LiteralPath (Join-Path $run 'run.err')|Where-Object{$_-match'^save failure:'}).Count) { throw 'Preview scope unexpectedly called or failed a game Save' }
$script:previewBackingObserved=[ordered]@{consumer=$previewBackingSummary;readbacks=68;csv_rows=26;crops=16;crop_pixels=32768;ppm_bytes=98512;controls=8;control_discriminating_pixels=$previewBackingControlPixels;calibration_pixel_checks=2176;local_menu_updates=65;gamepad_polls=85;keyboard_polls=85;mouse_polls=85;input_polls=255;private_game_saves=0;default_token='121827EE';old_default_pixel_parity=$false;underlays=[ordered]@{browse='445268';locked='75EDD7'};reference_scope='small actual-page backing ROI: opaque filled edge then explicit once-premultiplied selected tint; matching-state complete-page equality proves capture/adoption only; Weapon transition is not a raw colour oracle';png_count=0;png_crops=@();png_complete=$false}
if($debug) {
    $summaryPath=Join-Path $captures 'stage-preview-background-tune-summary.json'; $csvPath=Join-Path $captures 'stage-preview-background-tune.csv'; $transcript=Join-Path $captures 'stage-preview-background-tune-commands.log'
    foreach($path in @($summaryPath,$csvPath,$transcript)) {
        if(!(Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Preview required Debug evidence missing' }; $previewBackingInputs.Add($path)
    }
    $tune=Get-Content -LiteralPath $summaryPath -Raw|ConvertFrom-Json; $rows=@(Import-Csv -LiteralPath $csvPath)
    $counts=[ordered]@{commands=7;query_commands=1;tune_commands=3;reset_commands=2;presentation_save_commands=1;saved_tokens=1;states=12;readbacks=24;csv_rows=12;crops=0;roi_observations=12;roi_pixel_checks=24576;repeat_checks=12;explicit_stage_pushes=1;back_weapon_proceed_routes=4;tap_gestures=13;local_menu_updates=42;gamepad_polls=46;keyboard_polls=46;mouse_polls=46;input_polls=138;calibration_pixel_checks=768}
    Assert-PainterKeys $tune (@($counts.Keys)+$previewBackingZeros+@('scope')) 'Debug'
    foreach($key in $counts.Keys) { Assert-PainterInteger $tune $key $counts[$key] }; foreach($key in $previewBackingZeros) { Assert-PainterInteger $tune $key 0 }
    if($tune.scope-cne'debug-captured-next-screen-preview') { throw 'Preview Debug next-screen scope differs' }
    Assert-PainterCsvColumns $rows @('state','source_token','captured_token','context','document_revision','ledger_entries','repeat_match','raw_rgba_match','full_page_match','private_bytes','frozen_resources_plan_rng','scope') 12 'Debug'
    $states=@('baseline','edit-retained','cycle-retained','edit-reopened','reset-original-retained','reset-original-reopened','save-pending-retained','saved-retained','saved-reopened','post-save-edit-retained','reset-saved-retained','reset-saved-reopened')
    $sourceTokens=@('121827EE','2060C080','2060C080','2060C080','121827EE','121827EE','2060C080','2060C080','2060C080','35BCE1','2060C080','2060C080')
    $capturedTokens=@('121827EE','121827EE','121827EE','2060C080','2060C080','121827EE','121827EE','121827EE','2060C080','2060C080','2060C080','2060C080')
    $revisions=@(0,1,1,1,2,2,3,4,4,5,6,6); $ledgers=@(0,1,1,1,0,0,1,0,0,1,0,0)
    for($i=0;$i-lt12;++$i) {
        $row=$rows[$i]; $context=if($i-eq2){'random'}else{'crossfeed'}
        Assert-PainterFlags $row @('repeat_match','raw_rgba_match','full_page_match','private_bytes','frozen_resources_plan_rng')
        if($row.state-cne$states[$i] -or $row.source_token-cne$sourceTokens[$i] -or $row.captured_token-cne$capturedTokens[$i] -or $row.context-cne$context -or (Get-PainterCsvInteger $row 'document_revision')-ne$revisions[$i] -or (Get-PainterCsvInteger $row 'ledger_entries')-ne$ledgers[$i] -or $row.scope-cne'debug-captured-next-screen-preview') { throw 'Preview actual source/captured token, document revision/ledger or retained/fresh observation differs' }
    }
    if((Get-Item -LiteralPath $transcript).Length-le0 -or (Test-Path -LiteralPath (Get-PainterSavePath (Join-Path $captures 'stage-preview-background-tune-scratch/profile')))) { throw 'Preview transcript or no-game-Save guard differs' }
    foreach($name in @('source/tuning.json','source/presentation.json','staged/tuning.json','staged/presentation.json')) {
        $path=Join-Path $captures "stage-preview-background-tune-scratch/$name"; if(!(Test-Path -LiteralPath $path -PathType Leaf)) { throw 'Preview private source/staging evidence missing' }; $previewBackingInputs.Add($path)
    }
    foreach($name in @('tuning.json','presentation.json')) {
        $a=Join-Path $captures "stage-preview-background-tune-scratch/source/$name"; $b=Join-Path $captures "stage-preview-background-tune-scratch/staged/$name"
        if((Get-FileHash -LiteralPath $a).Hash-cne(Get-FileHash -LiteralPath $b).Hash) { throw 'Preview saved source/staged bytes differ' }
    }
    $script:previewBackingObserved.developer_commands=$tune; $script:previewBackingObserved.readbacks += $tune.readbacks; $script:previewBackingObserved.csv_rows += $tune.csv_rows
    $script:previewBackingObserved.calibration_pixel_checks=2944; $script:previewBackingObserved.local_menu_updates=107
    $script:previewBackingObserved.gamepad_polls=131; $script:previewBackingObserved.keyboard_polls=131; $script:previewBackingObserved.mouse_polls=131; $script:previewBackingObserved.input_polls=393
} elseif(@(Get-ChildItem -LiteralPath $captures -Filter 'stage-preview-background-tune-*').Count) { throw 'Release preview leaf must contain no developer artifacts' }
$script:previewBackingVerified=[ordered]@{directory=[IO.Path]::GetFullPath($captures);ppms=$previewBackingPpmEvidence;inputs=@(foreach($path in $previewBackingInputs){[ordered]@{path=$path;sha256=(Get-FileHash -LiteralPath $path).Hash}})}
$result.observed_counts=$script:previewBackingObserved

function Complete-StagePreviewBackgroundColourEvidence {
    param([Parameter(Mandatory)][string]$Directory)
    $evidence = Complete-PainterPngEvidence -Directory $Directory -Context $script:previewBackingVerified `
        -PngFilter 'stage-preview-background-colour-*.png' -Label 'Preview backing' -ExpectedCount 16 `
        -WriteMetadata -Scope { param($ppm) $ppm.scope }
    $script:previewBackingObserved.png_crops=$evidence; $script:previewBackingObserved.png_count=16; $script:previewBackingObserved.png_pixels=32768
    $script:previewBackingObserved.png_rgb_bytes=98304; $script:previewBackingObserved.png_complete=$true
}
