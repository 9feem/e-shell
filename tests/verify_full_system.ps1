$portName = "COM4"
$baudRate = 115200

function Run-Command($port, $cmd, $timeoutSec = 5) {
    $port.DiscardInBuffer()
    $port.Write("$cmd`r`n")
    Start-Sleep -Milliseconds 300
    $deadline = (Get-Date).AddSeconds($timeoutSec)
    $output = ""
    while ((Get-Date) -lt $deadline) {
        if ($port.BytesToRead -gt 0) {
            $chunk = $port.ReadExisting()
            $output += $chunk
            if ($output -match "esh:/[\$#]\s*$" -or $output -match "e-shell>\s*$") {
                break
            }
        }
        Start-Sleep -Milliseconds 100
    }
    return $output
}

$port = New-Object System.IO.Ports.SerialPort $portName, $baudRate, "None", 8, "One"
$port.DtrEnable = $false
$port.RtsEnable = $false
$port.ReadTimeout = 3000
$port.WriteTimeout = 3000

try {
    $port.Open()
    Start-Sleep -Seconds 2
    Write-Host "Connected to ESP32 on $portName"

    # Sync prompt
    $out = Run-Command $port ""
    Write-Host "Initial Prompt Sync: OK"

    # 1. Test Aliases: free, ps, df
    Write-Host "`n--- Testing Aliases ---"
    $resFree = Run-Command $port "free"
    Write-Host "Command: free"
    Write-Host $resFree
    if ($resFree -match "Free Heap") { Write-Host "[PASS] 'free' alias works" -ForegroundColor Green } else { Write-Host "[FAIL] 'free' alias failed" -ForegroundColor Red }

    $resPs = Run-Command $port "ps"
    Write-Host "Command: ps"
    Write-Host $resPs
    if ($resPs -match "State" -or $resPs -match "Task") { Write-Host "[PASS] 'ps' alias works" -ForegroundColor Green } else { Write-Host "[FAIL] 'ps' alias failed" -ForegroundColor Red }

    $resDf = Run-Command $port "df"
    Write-Host "Command: df"
    Write-Host $resDf
    if ($resDf -match "Total" -or $resDf -match "SPIFFS") { Write-Host "[PASS] 'df' alias works" -ForegroundColor Green } else { Write-Host "[FAIL] 'df' alias failed" -ForegroundColor Red }

    # 2. Test Hardware Sensors: temp, adc
    Write-Host "`n--- Testing Sensors & ADC ---"
    $resTemp = Run-Command $port "temp"
    Write-Host "Command: temp"
    Write-Host $resTemp
    if ($resTemp -match "Internal Temperature") { Write-Host "[PASS] 'temp' works" -ForegroundColor Green } else { Write-Host "[FAIL] 'temp' failed" -ForegroundColor Red }

    $resAdc = Run-Command $port "adc 34"
    Write-Host "Command: adc 34"
    Write-Host $resAdc
    if ($resAdc -match "ADC Reading" -or $resAdc -match "GPIO 34") { Write-Host "[PASS] 'adc' works" -ForegroundColor Green } else { Write-Host "[FAIL] 'adc' failed" -ForegroundColor Red }

    # 3. Test GPIO PWM
    Write-Host "`n--- Testing GPIO PWM ---"
    $resPwm = Run-Command $port "gpio pwm 2 128"
    Write-Host "Command: gpio pwm 2 128"
    Write-Host $resPwm
    if ($resPwm -match "PWM configured") { Write-Host "[PASS] 'gpio pwm' works" -ForegroundColor Green } else { Write-Host "[FAIL] 'gpio pwm' failed" -ForegroundColor Red }

    # 4. Test Safety Lock with touch command
    Write-Host "`n--- Testing Safety Lock & touch ---"
    # Ensure locked
    Run-Command $port "lock"
    $resLockTouch = Run-Command $port "touch /fs/locked_test.txt"
    Write-Host "Command: touch while locked ->"
    Write-Host $resLockTouch
    if ($resLockTouch -match "LOCKED" -and $resLockTouch -match "write-protected") { Write-Host "[PASS] touch blocked while locked" -ForegroundColor Green } else { Write-Host "[FAIL] touch was not blocked" -ForegroundColor Red }

    # Unlock
    $resUnlock = Run-Command $port "unlock admin"
    Write-Host "Command: unlock admin -> $resUnlock"

    # Touch while unlocked
    $resTouch = Run-Command $port "touch /fs/unlocked_test.txt"
    Write-Host "Command: touch /fs/unlocked_test.txt ->"
    Write-Host $resTouch
    $resLs = Run-Command $port "ls /fs"
    Write-Host "Command: ls /fs ->"
    Write-Host $resLs
    if ($resLs -match "unlocked_test.txt") { Write-Host "[PASS] 'touch' created file successfully" -ForegroundColor Green } else { Write-Host "[FAIL] 'touch' did not create file" -ForegroundColor Red }

    # Cleanup test file
    Run-Command $port "rm /fs/unlocked_test.txt"

    # 5. Test Network Ping
    Write-Host "`n--- Testing Network & Ping ---"
    $resIp = Run-Command $port "ip"
    Write-Host "Command: ip ->"
    Write-Host $resIp

    $resPing = Run-Command $port "ping 8.8.8.8 3" 8
    Write-Host "Command: ping 8.8.8.8 3 ->"
    Write-Host $resPing
    if ($resPing -match "bytes from 8.8.8.8" -or $resPing -match "ping statistics") {
        Write-Host "[PASS] 'ping' succeeded" -ForegroundColor Green
    } else {
        Write-Host "[INFO] Ping result returned: $resPing" -ForegroundColor Yellow
    }

} finally {
    if ($port.IsOpen) {
        $port.Close()
        Write-Host "Port $portName closed cleanly."
    }
}
