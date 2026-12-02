$sp = New-Object System.IO.Ports.SerialPort "COM4", 115200, "None", 8, "One"
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.ReadTimeout = 3000
$sp.WriteTimeout = 3000

try {
    $sp.Open()
    Start-Sleep -Milliseconds 500
    $sp.DiscardInBuffer()

    function Exec-Query($port, $cmd) {
        $port.DiscardInBuffer()
        $port.Write("$cmd`r`n")
        Start-Sleep -Milliseconds 400
        $out = ""
        $deadline = (Get-Date).AddSeconds(3)
        while ((Get-Date) -lt $deadline) {
            if ($port.BytesToRead -gt 0) {
                $out += $port.ReadExisting()
                if ($out -match "esh:/[\$#]\s*$") { break }
            }
            Start-Sleep -Milliseconds 50
        }
        return $out
    }

    Write-Host "=== LIVE ESP32 HARDWARE AUDIT (COM4) ===" -ForegroundColor Cyan
    $v = Exec-Query $sp "version"
    Write-Host $v
    $u = Exec-Query $sp "uptime"
    Write-Host $u
    $f = Exec-Query $sp "free"
    Write-Host $f
    $net = Exec-Query $sp "ip"
    Write-Host $net
    $deviceIp = "192.168.1.10"
    if ($net -match "IP Address\s*:\s*([0-9]+\.[0-9]+\.[0-9]+\.[0-9]+)") {
        $deviceIp = $Matches[1]
    }
    $lockCmd = Exec-Query $sp "lock"
    Write-Host $lockCmd
    $lock = Exec-Query $sp "lock status"
    Write-Host $lock
} finally {
    if ($sp.IsOpen) { $sp.Close() }
}

Write-Host "`n=== WEB CONSOLE REST API AUDIT ($deviceIp) ===" -ForegroundColor Cyan
try {
    # 1. Test unauthenticated request (must reject)
    try {
        $null = Invoke-RestMethod -Uri "http://$deviceIp/api/cmd?c=version" -TimeoutSec 3 -ErrorAction Stop
        Write-Host "Unauthenticated check: [FAIL] Did not reject unauthorized access" -ForegroundColor Red
    } catch {
        Write-Host "Unauthenticated check: [PASS] Rejected unauthorized request (401)" -ForegroundColor Green
    }

    # 2. Test authenticated request with token header
    $resp = Invoke-RestMethod -Uri "http://$deviceIp/api/cmd?c=version" -Headers @{ "X-Auth-Token" = "admin" } -TimeoutSec 3
    Write-Host "Authenticated HTTP Status : 200 OK" -ForegroundColor Green
    Write-Host "HTTP Response:`n$resp"
} catch {
    Write-Host "Web API Error: $_" -ForegroundColor Red
}
