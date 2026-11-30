param(
    [string]$Port = "COM4",
    [int]$Baud = 115200,
    [string]$EspIp = "192.168.1.10"
)

$ErrorActionPreference = "Continue"

Write-Host "==========================================================" -ForegroundColor Red
Write-Host "      E-SHELL BRUTAL CHAOS & STRESS TORTURE TEST          " -ForegroundColor Red
Write-Host "==========================================================" -ForegroundColor Red

$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, "None", 8, "One"
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.ReadTimeout = 4000
$sp.WriteTimeout = 4000

try {
    $sp.Open()
} catch {
    Write-Error "Cannot open $Port : $_"
    exit 1
}

Start-Sleep -Milliseconds 600
$sp.DiscardInBuffer()

function Send-Cmd($cmd, $timeoutSec = 6) {
    $sp.DiscardInBuffer()
    $sp.Write("$cmd`r`n")
    Start-Sleep -Milliseconds 200
    $deadline = (Get-Date).AddSeconds($timeoutSec)
    $output = ""
    while ((Get-Date) -lt $deadline) {
        if ($sp.BytesToRead -gt 0) {
            $chunk = $sp.ReadExisting()
            $output += $chunk
            if ($output -match "esh:[^>]*>\s*$") {
                break
            }
        }
        Start-Sleep -Milliseconds 50
    }
    return $output
}

function Get-Heap() {
    $out = Send-Cmd "free" 3
    if ($out -match "Current Free Heap\s*:\s*(\d+)\s*bytes") {
        return [int]$matches[1]
    }
    return 0
}

# Sync prompt
Send-Cmd "" 2
$baselineHeap = Get-Heap
Write-Host "`n[*] Initial Baseline Free Heap: $baselineHeap bytes" -ForegroundColor Yellow

$passed = 0
$totalTests = 0

# -------------------------------------------------------------
# TEST 1: Buffer Overflow Attack (500-byte raw flood)
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 1/6] Buffer Overflow Flood (500 chars > 256 buffer limit)..." -ForegroundColor Cyan
$giantInput = "echo " + ("A" * 500)
$sp.DiscardInBuffer()
$sp.Write("$giantInput`r`n")
Start-Sleep -Seconds 1
$res1 = Send-Cmd "echo OK" 3
if ($res1 -match "OK") {
    Write-Host "[PASS] Buffer overflow handled safely without crash!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] System hung or crashed after 500-char input!" -ForegroundColor Red
}

# -------------------------------------------------------------
# TEST 2: Argument Flooding & Unmatched Quotes
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 2/6] Argument Flooding (60 arguments) & Unmatched Quotes..." -ForegroundColor Cyan
$argFlood = "echo " + ((1..60 | ForEach-Object { "arg$_" }) -join " ")
$res2a = Send-Cmd $argFlood 3
$res2b = Send-Cmd 'echo "unclosed double quote without end' 3
$res2c = Send-Cmd "echo 'unclosed single quote" 3
if ($res2a -match "arg" -and $res2b -match "unclosed" -and $res2c -match "unclosed") {
    Write-Host "[PASS] Argument flood & unclosed quotes handled cleanly!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] Issues handling malformed parser tokens." -ForegroundColor Red
}

# -------------------------------------------------------------
# TEST 3: Circular Script Stack Bomb (Recursion Protection)
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 3/6] Circular Script Stack Bomb (Self-executing script)..." -ForegroundColor Cyan
Send-Cmd "unlock admin" 2
Send-Cmd "write /fs/bomb.txt `"`# bomb script`"" 2
Send-Cmd "append /fs/bomb.txt `"echo Bomb Tick`"" 2
Send-Cmd "append /fs/bomb.txt `"exec /fs/bomb.txt`"" 2

$resBomb = Send-Cmd "exec /fs/bomb.txt" 5
Write-Host "Bomb execution output:"
Write-Host $resBomb
if ($resBomb -match "Circular script execution detected" -or $resBomb -match "already active" -or $resBomb -match "Max script") {
    Write-Host "[PASS] Stack Bomb caught and aborted successfully! Stack protected!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] Stack Bomb was not intercepted!" -ForegroundColor Red
}
Send-Cmd "rm /fs/bomb.txt" 2

# -------------------------------------------------------------
# TEST 4: File IO Thrashing (Create, Append, Read, Delete in Loop)
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 4/6] SPIFFS File IO Thrashing (Rapid Create/Append/Delete 10 files)..." -ForegroundColor Cyan
Send-Cmd "unlock admin" 2
$fileErrors = 0
for ($i = 1; $i -le 10; $i++) {
    $w = Send-Cmd "write /fs/t_$i.txt `"Thrash data $i`"" 2
    if ($w -notmatch "written") { $fileErrors++ }
    $a = Send-Cmd "append /fs/t_$i.txt `" Append $i`"" 2
}
$resLs = Send-Cmd "ls /fs" 3
Write-Host "File listing after thrash: $(($resLs -split "`n").Count) lines"
for ($i = 1; $i -le 10; $i++) {
    Send-Cmd "rm /fs/t_$i.txt" 2 | Out-Null
}
$resLsAfter = Send-Cmd "ls /fs" 3
if ($fileErrors -eq 0 -and $resLsAfter -match "Total: 0 file") {
    Write-Host "[PASS] 10 files created, modified, and deleted with zero errors!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] File thrashing had errors ($fileErrors errors)." -ForegroundColor Red
}

# -------------------------------------------------------------
# TEST 5: Peripheral & Network Edge Cases (Illegal Pins & Timeouts)
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 5/6] Invalid Peripherals & Unreachable Host Ping..." -ForegroundColor Cyan
$resAdcBad = Send-Cmd "adc 99" 2
$resGpioBad = Send-Cmd "gpio write 99 1" 2
$resPingTimeout = Send-Cmd "ping 192.0.2.1 2" 8
Write-Host "Ping unreachable output: $resPingTimeout"
if (($resAdcBad -match "Error" -or $resAdcBad -match "Invalid") -and
    ($resGpioBad -match "Error" -or $resGpioBad -match "Invalid") -and
    ($resPingTimeout -match "100% packet loss" -or $resPingTimeout -match "timeout" -or $resPingTimeout -match "0 received")) {
    Write-Host "[PASS] Illegal pins rejected, and ping timeout handled cleanly without freeze!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] Invalid hardware or ping timeout handling anomaly." -ForegroundColor Red
}

# -------------------------------------------------------------
# TEST 6: Web Server DoS / Hammering (50 concurrent/rapid HTTP requests)
# -------------------------------------------------------------
$totalTests++
Write-Host "`n[Test 6/6] Web Console Hammering (50 rapid REST requests to $EspIp)..." -ForegroundColor Cyan
$httpErrors = 0
$url = "http://$EspIp/api/cmd?c=temp&auth=admin"
for ($i = 1; $i -le 50; $i++) {
    try {
        $resp = Invoke-RestMethod -Uri $url -TimeoutSec 2 -ErrorAction Stop
    } catch {
        $httpErrors++
    }
}
Write-Host "HTTP Hammering: 50 requests sent, $httpErrors failed."
$resAfterHttp = Send-Cmd "echo ALIVE" 2
if ($httpErrors -le 2 -and $resAfterHttp -match "ALIVE") {
    Write-Host "[PASS] Web server survived 50-request blast and Shell remained alive!" -ForegroundColor Green
    $passed++
} else {
    Write-Host "[FAIL] Web server crashed or Shell hung under HTTP load." -ForegroundColor Red
}

# -------------------------------------------------------------
# Post-Chaos Memory & Stability Audit
# -------------------------------------------------------------
Start-Sleep -Seconds 2
$finalHeap = Get-Heap
$heapDelta = $finalHeap - $baselineHeap
Write-Host "`n==========================================================" -ForegroundColor Red
Write-Host "                  TORTURE TEST SUMMARY                    " -ForegroundColor Red
Write-Host "==========================================================" -ForegroundColor Red
$color = if ($passed -eq $totalTests) { "Green" } else { "Yellow" }
Write-Host "Tests Passed  : $passed / $totalTests" -ForegroundColor $color
Write-Host "Baseline Heap : $baselineHeap bytes"
Write-Host "Final Heap    : $finalHeap bytes"
Write-Host "Heap Delta    : $heapDelta bytes"

if ($heapDelta -ge -1024 -and $passed -eq $totalTests) {
    Write-Host "`n>>> [SYSTEM IS ROCK-SOLID & PRODUCTION-GRADE] <<<" -ForegroundColor Green
} else {
    Write-Host "`n>>> [WARNING: ANOMALIES DETECTED] <<<" -ForegroundColor Yellow
}

Send-Cmd "lock" 2 | Out-Null
$sp.Close()
Write-Host "Port closed. System safely LOCKED."
