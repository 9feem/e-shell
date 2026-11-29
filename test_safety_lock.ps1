$port = New-Object System.IO.Ports.SerialPort "COM4", 115200, "None", 8, "One"
$port.ReadTimeout = 2000
$port.WriteTimeout = 2000
$port.Open()

function Send-Cmd($cmd) {
    $port.Write($cmd + "`r`n")
    Start-Sleep -Milliseconds 400
    $output = ""
    while ($port.BytesToRead -gt 0) {
        $output += $port.ReadExisting()
        Start-Sleep -Milliseconds 100
    }
    return $output
}

# Flush initial buffer
Start-Sleep -Milliseconds 500
$port.ReadExisting() | Out-Null

Write-Host "=== TEST 1: Attempting 'config set' while LOCKED ==="
$out1 = Send-Cmd "config set prompt fake"
Write-Host $out1

Write-Host "=== TEST 2: Attempting 'write' file while LOCKED ==="
$out2 = Send-Cmd "write /fs/safety.txt 'blocked text'"
Write-Host $out2

Write-Host "=== TEST 3: Unlocking with WRONG password ==="
$out3 = Send-Cmd "unlock wrongpass"
Write-Host $out3

Write-Host "=== TEST 4: Unlocking with CORRECT password (admin) ==="
$out4 = Send-Cmd "unlock admin"
Write-Host $out4

Write-Host "=== TEST 5: Attempting 'config set' while UNLOCKED ==="
$out5 = Send-Cmd "config set safety_test active"
Write-Host $out5

Write-Host "=== TEST 6: Re-locking system ==="
$out6 = Send-Cmd "lock"
Write-Host $out6

Write-Host "=== TEST 7: Verifying system is LOCKED again ==="
$out7 = Send-Cmd "config set prompt fake2"
Write-Host $out7

$port.Close()
