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
# Discard any boot logs
$sp.DiscardInBuffer()

function Send-Cmd($cmd, $waitMs = 300) {
    $sp.DiscardInBuffer()
    $sp.Write("$cmd`r`n")
    Start-Sleep -Milliseconds $waitMs
    $res = ""
    while ($sp.BytesToRead -gt 0) {
        $res += $sp.ReadExisting()
        Start-Sleep -Milliseconds 80
    }
    return $res
}

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "   E-SHELL CORE INFRASTRUCTURE VERIFICATION SUITE         " -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

$allPass = $true

# Test 1: Handshake & Help
Write-Host "[1/7] Testing Shell Prompt & Built-in Registry..." -NoNewline
$r1 = Send-Cmd "help"
if ($r1 -match "system" -and $r1 -match "config" -and $r1 -match "exec" -and $r1 -match "time") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host $r1
}

# Test 2: System & FreeRTOS Telemetry
Write-Host "[2/7] Testing System, Memory, Tasks Telemetry..." -NoNewline
$r2 = Send-Cmd "system"
$r2_mem = Send-Cmd "memory"
$r2_tasks = Send-Cmd "tasks"
if ($r2 -match "ESP32" -and $r2_mem -match "Free Heap" -and $r2_tasks -match "State") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
}

# Test 3: Safety Lock & Persistent NVS Config Engine
Write-Host "[3/7] Testing Safety Lock & NVS Config Engine..." -NoNewline
# 3.1 Verify locked initially
$r3_blocked = Send-Cmd "config set test_node 9988"
# 3.2 Unlock with admin password
$null = Send-Cmd "unlock admin"
$null = Send-Cmd "config set test_node 9988"
$r3_get = Send-Cmd "config get test_node"
$r3_list = Send-Cmd "config list"
$null = Send-Cmd "config delete test_node"
$r3_del = Send-Cmd "config get test_node"

if ($r3_blocked -match "LOCKED" -and $r3_get -match "9988" -and $r3_list -match "test_node" -and ($r3_del -match "not found" -or $r3_del -notmatch "9988")) {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host "Blocked: $r3_blocked"
    Write-Host "Get: $r3_get"
    Write-Host "List: $r3_list"
    Write-Host "Del: $r3_del"
}

# Test 4: SPIFFS File System Engine
Write-Host "[4/7] Testing SPIFFS File System (write/cat/ls/rm)..." -NoNewline
$null = Send-Cmd "write /fs/core_test.txt CoreReady2026"
$r4_cat = Send-Cmd "cat /fs/core_test.txt"
$r4_ls = Send-Cmd "ls /fs"
$null = Send-Cmd "rm /fs/core_test.txt"
$r4_rm = Send-Cmd "cat /fs/core_test.txt"

if ($r4_cat -match "CoreReady2026" -and $r4_ls -match "core_test.txt" -and $r4_rm -match "Cannot open file") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host "Cat: $r4_cat"
    Write-Host "Ls: $r4_ls"
    Write-Host "Rm result: $r4_rm"
}

# Test 5: Script Engine Execution
Write-Host "[5/7] Testing Script Engine (exec)..." -NoNewline
$null = Send-Cmd "write /fs/batch.esh ""echo Step1_Done"""
$null = Send-Cmd "append /fs/batch.esh ""echo Step2_Done"""
$r5_exec = Send-Cmd "exec /fs/batch.esh" 500
$null = Send-Cmd "rm /fs/batch.esh"

if ($r5_exec -match "Step1_Done" -and $r5_exec -match "Step2_Done") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host "Exec result: $r5_exec"
}

# Test 6: RTC & Time Subsystem
Write-Host "[6/7] Testing Real-Time Clock & Time Engine..." -NoNewline
$r6 = Send-Cmd "time"
if ($r6 -match "Current System Time") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host $r6
}

# Test 7: Hardware GPIO Control
Write-Host "[7/7] Testing Hardware Peripheral GPIO Control..." -NoNewline
$null = Send-Cmd "gpio mode 2 out"
$r7_high = Send-Cmd "gpio write 2 1"
$r7_read = Send-Cmd "gpio read 2"
$null = Send-Cmd "gpio write 2 0"

if ($r7_read -match "Value: 1" -or $r7_read -match "1") {
    Write-Host " PASS" -ForegroundColor Green
} else {
    Write-Host " FAIL" -ForegroundColor Red
    $allPass = $false
    Write-Host $r7_read
}

# Re-lock system at end of tests
$null = Send-Cmd "lock"

$sp.Close()

Write-Host "----------------------------------------------------------"
if ($allPass) {
    Write-Host ">>> ALL CORE INFRASTRUCTURE TESTS PASSED 7/7 <<<" -ForegroundColor Green
} else {
    Write-Host ">>> SOME CORE TESTS FAILED <<<" -ForegroundColor Red
}
