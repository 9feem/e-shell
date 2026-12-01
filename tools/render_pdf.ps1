$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$chrome = "C:\Program Files\Google\Chrome\Application\chrome.exe"
$scriptDir = if ($PSScriptRoot) { $PSScriptRoot } else { Get-Location }
$repoRoot = Resolve-Path (Join-Path $scriptDir "..")
$htmlPath = Join-Path $repoRoot "docs\E-Shell_Manual_v1.0.1.html"
$pdfPath = Join-Path $repoRoot "docs\E-Shell_Manual_v1.0.1.pdf"

if (Test-Path $pdfPath) {
    Remove-Item -Force $pdfPath
}

if (Test-Path $edge) {
    Write-Output "Using Microsoft Edge..."
    Start-Process -FilePath $edge -ArgumentList "--headless", "--disable-gpu", "--no-sandbox", "--print-to-pdf=`"$pdfPath`"", "`"$htmlPath`"" -Wait
} elseif (Test-Path $chrome) {
    Write-Output "Using Google Chrome..."
    Start-Process -FilePath $chrome -ArgumentList "--headless", "--disable-gpu", "--no-sandbox", "--print-to-pdf=`"$pdfPath`"", "`"$htmlPath`"" -Wait
} else {
    Write-Error "Neither Chrome nor Edge found."
}

Start-Sleep -Seconds 1
if (Test-Path $pdfPath) {
    $item = Get-Item $pdfPath
    Write-Output "PDF Created successfully! Size: $($item.Length) bytes ($([math]::Round($item.Length / 1KB, 2)) KB)"
} else {
    Write-Error "Failed to generate PDF."
}
