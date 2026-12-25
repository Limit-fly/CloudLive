param([string]$Path='login-test.log')
$ErrorActionPreference='Stop'
$lines=Get-Content -LiteralPath $Path -Encoding UTF8
$groups=$lines | Group-Object {($_ -split ' ',2)[0]}
if($groups.Count -ne 3){throw 'Expected three login tests'}
foreach($g in $groups){
    $rows=@($g.Group | ForEach-Object {($_ -split ' ',2)[1]})
    $required=@('qr-ready','qt-qr-and-panel','tab-password','tab-sms','password-focus','phone-focus','code-focus')
    $tokens=$rows -split ','
    foreach($key in $required){
        if($key -notin $tokens){throw "$($g.Name) missing $key"}
    }
    $forms=@($rows | Where-Object {$_ -match 'code-focus|password-focus'})
    if($forms.Count -lt 3 -or $forms[-1] -notmatch 'code-focus' -or $forms[-2] -notmatch 'password-focus' -or $forms[-3] -notmatch 'code-focus'){
        throw "$($g.Name) failed switching between SMS and password"
    }
    if($forms[-1] -notmatch 'sms-entry|sms-visible|send-control'){throw "$($g.Name) SMS control not found"}
    "$($g.Name) PASS QR / SMS / password / SMS, no submission"
}
