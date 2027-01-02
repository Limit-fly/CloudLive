param([string]$LogFile="check.log", [switch]$RequireEditor)
$ErrorActionPreference="Stop"
$rows=Get-Content -LiteralPath $LogFile -Encoding utf8
$hosts=@('live.bilibili.com','www.douyu.com','live.douyin.com')
$frames=@{}
$problems=@()
$hiddenAt=@(16,36,56,76)
$inactive=0
foreach($site in 0..2){
    $samples=@($rows | Where-Object {$_ -match "^webchat $site (18000|19000) 1 "})
    if($samples.Count -ne 2){
        $problems+="Web chat corners or scrollbars failed on $site"
    }else{
        $before=$samples[0].Split(' ')
        $after=$samples[1].Split(' ')
        if(($before[4..6] -join ' ') -ne ($after[4..6] -join ' ')){
            $problems+="Web chat dock moved on $site"
        }
        if($RequireEditor -and ($before[7] -ne '1' -or $after[8] -ne '1' -or
            [math]::Abs([double]$before[9]-[double]$after[9]) -gt 1)){
            $problems+="Editor missing, unfocused or displaced on $site"
        }
    }
    if($rows -notcontains "wheel $site down=1 back=1"){$problems+="Wheel navigation failed on $site"}
    if(!($rows -match "^list $site count [0-9]+ images 15$")){
        $problems+="Platform $site missing first-page covers"
    }
}
$states=@{16='0';18='0';28='';36='1';38='1';48='';56='2';58='2';62='2';71='02';76='012';82='012';87='012';91='12';94='2';98=''}
foreach($t in ($states.Keys | Sort-Object)){
    if($hiddenAt -contains $t -and $rows -notcontains "restore $t visible=1"){$problems+="Restore control missing at $t"}
    # At 48s the Douyin feed is still in the foreground until the 49.5s room selection.
    $visibleFeed=$t -eq 48 -and $rows -contains 'foreground-directory 48 [true,0]'
    if(!$visibleFeed -and $rows -notcontains "catalog $t [true,0]"){$problems+="Directory reader not unloaded at $t"}
    foreach($site in 0..2){
        $line=$rows | Where-Object { $_ -match "^$t $site " }
        if(!$line){$problems+="Missing sample $t $site";continue}
        $data=ConvertFrom-Json ($line -split ' ',3)[2]
        if(!$states[$t].Contains([string]$site)){
            if($data[0] -or $data[3] -ne 0 -or !$data[4] -or $data[5] -ne 0){
                $problems+="Inactive stream $site still loaded at $t"
            }else{$inactive++}
            continue
        }
        $v=$data[1]
        if($data[0] -ne $hosts[$site] -or !$v -or $v[0] -ne "visible" -or $v[1] -le 0 -or !$v[4] -or $v[5]){
            $problems+="No visible playback at $t on $site";continue
        }
        $primary=$site -eq [int]$states[$t].Substring($states[$t].Length-1)
        $multi=$t -ge 62 -and $t -le 94
        $chatExpected=!$primary -or $hiddenAt -notcontains $t
        $dockExpected=[int]($multi -and $chatExpected)
        if($rows -notcontains "dock $t $site visible=$dockExpected overlap=0"){$problems+="Native chat layout failed on $site at $t"}
        # Keep the entire source visible. The element fills the viewport, with letterboxing for mismatched ratios.
        # The width is checked against the viewport separately below.
        if($primary -and !$chatExpected -and ($data[2][8] -ne "contain" -or $data[2][9] -le 0 -or $data[2][9] -ne $data[2][10])){$problems+="Not filling viewport at $t"}
        # Compare the video edge to the panel's actual left edge. clientWidth excludes the scrollbar.
        if(!$multi -and $chatExpected -and ($data[2][8] -ne "contain" -or [math]::Abs($data[2][7]-$data[2][4]) -gt 2)){$problems+="Chat not fitting beside video at $t"}
        if($v[6] -or $data[2][3] -ne ($chatExpected -and !$multi) -or $data[2][2] -ne $chatExpected){
            $problems+="Audio/chat state mismatch at $t on $site"
        }
        if(($multi -or !$chatExpected) -and [math]::Abs($data[2][7]-$data[6]) -gt 2){$problems+="Video not expanded at $t on $site"}
        if($t -eq 82){$frames[$site]=$v[3]}
        if($t -eq 87){
            $delta=$v[3]-$frames[$site]
            if($delta -le 0){$problems+="No video progress on $site"}
            Write-Output "$($hosts[$site]) +$delta frames"
        }
    }
}
if($problems.Count){throw ($problems -join [Environment]::NewLine)}
Write-Output "$inactive inactive samples: blank document, zero media elements and zero resource entries"
Write-Output 'PASS: 15 covers, wheel paging, full-size video and chat restoration, sound, 1/2/3/2/1 layout, inactive documents unloaded'
