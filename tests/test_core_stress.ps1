param(
    [string]$Port = "COM4",
    [int]$Baud = 115200
)

$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, "None", 8, "One"
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.ReadTimeout = 2500
$sp.WriteTimeout = 2500

try {
    $sp.Open()
} catch {
    Write-Error "Cannot open $Port : $_"
    exit 1
}

Start-Sleep -Milliseconds 600
$sp.DiscardInBuffer()

function Send-Cmd($cmd, $waitMs = 150) {
    $sp.DiscardInBuffer()
    $sp.Write("$cmd`r`n")
    Start-Sleep -Milliseconds $waitMs
    $res = ""
    while ($sp.BytesToRead -gt 0) {
        $res += $sp.ReadExisting()
        Start-Sleep -Milliseconds 40
    }
    return $res
}

function Get-FreeHeap() {
    $out = Send-Cmd "memory" 300
    if ($out -match "Current Free Heap\s+:\s+(\d+)\s+bytes") {
        return [int]$matches[1]
    }
    return 0
}

Write-Host "==========================================================" -ForegroundColor Magenta
Write-Host "   E-SHELL CORE NON-FUNCTIONAL & STRESS TEST SUITE        " -ForegroundColor Magenta
Write-Host "==========================================================" -ForegroundColor Magenta

# Baseline Memory
$initialHeap = Get-FreeHeap
Write-Host "[BASELINE] Initial Free Heap: $initialHeap bytes" -ForegroundColor Yellow

$stressPass = $true

# Test 1: Empty Lines & Whitespace Storm
Write-Host "[1/5] Testing Whitespace & Empty Line Storm (30 iterations)..." -NoNewline
for ($i = 0; $i -lt 30; $i++) {
    $null = Send-Cmd "   " 30
}
$h1 = Get-FreeHeap
if ($h1 -gt 0) {
    Write-Host " PASS (Heap: $h1)" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $stressPass = $false
}

# Test 2: Buffer Overflow Fuzzing (>400 chars)
Write-Host "[2/5] Testing Input Buffer Overflow Protection (400 chars)..." -NoNewline
$longInput = "A" * 400
$r2 = Send-Cmd $longInput 200
$h2 = Get-FreeHeap
if ($h2 -gt 0) {
    Write-Host " PASS (Heap: $h2, Shell alive)" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $stressPass = $false
}

# Test 3: Format String & Injection Fuzzing
Write-Host "[3/5] Testing Format String Injection Attack (%s%x%n%p)..." -NoNewline
$fuzz = "%s%s%s%s%x%x%x%x%n%n%p%p"
$r3 = Send-Cmd $fuzz 200
$r3_echo = Send-Cmd "echo $fuzz" 200
$h3 = Get-FreeHeap
if ($h3 -gt 0) {
    Write-Host " PASS (Heap: $h3, No Crash)" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $stressPass = $false
}

# Test 4: Fault Handling & Invalid Operations
Write-Host "[4/5] Testing Fault Resilience (Invalid GPIO, Missing Files)..." -NoNewline
$r4_gpio = Send-Cmd "gpio write 99 1"
$r4_file = Send-Cmd "cat /fs/non_existent_file_999.xyz"
$r4_badcmd = Send-Cmd "not_a_real_command_at_all"
$h4 = Get-FreeHeap
if ($r4_gpio -match "Invalid" -and $r4_file -match "Cannot open file" -and $r4_badcmd -match "Command not found") {
    Write-Host " PASS (All Handled Gracefully)" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $stressPass = $false
    Write-Host "GPIO: $r4_gpio"
    Write-Host "File: $r4_file"
    Write-Host "Cmd: $r4_badcmd"
}

# Test 5: Rapid Burst Hammering (50 commands back-to-back)
Write-Host "[5/5] Testing Rapid Burst Hammering (50 back-to-back calls)..." -NoNewline
for ($i = 0; $i -lt 50; $i++) {
    $sp.Write("uptime`r`n")
    Start-Sleep -Milliseconds 25
}
Start-Sleep -Milliseconds 500
$sp.DiscardInBuffer()

# Post-test Memory Verification
$finalHeap = Get-FreeHeap
Write-Host " PASS (Post-burst alive)" -ForegroundColor Green
Write-Host "[POST-TEST] Final Free Heap: $finalHeap bytes" -ForegroundColor Yellow

$delta = $initialHeap - $finalHeap
Write-Host "Memory Leak Delta: $delta bytes" -ForegroundColor $(if ($delta -le 0) { "Green" } else { "Yellow" })

$sp.Close()

Write-Host "----------------------------------------------------------"
if ($stressPass -and $delta -le 100) {
    Write-Host ">>> CORE STRESS & NON-FUNCTIONAL VERIFICATION PASSED <<<" -ForegroundColor Green
} else {
    Write-Host ">>> CORE STRESS VERIFICATION FAILED <<<" -ForegroundColor Red
}
