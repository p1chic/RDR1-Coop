# Crea RDR1-Coop-<version>.zip con el mod compilado, el ini y el LEEME.
$ErrorActionPreference = 'Stop'
$raiz = Split-Path $PSScriptRoot
$v = [regex]::Match((Get-Content "$raiz\src\rdr1coop.cpp" -Raw), 'COOP_VERSION "([\d.]+)"').Groups[1].Value
if (-not $v) { throw 'No encuentro la version' }
$t = "$raiz\obj\zip"; New-Item -ItemType Directory -Force $t | Out-Null
Copy-Item "$raiz\salida\RDR1Coop.asi", "$raiz\RDR1Coop.ini" $t -Force
(Get-Content "$raiz\LEEME.txt" -Raw).Replace('{VERSION}', $v) -replace "(?<!`r)`n", "`r`n" | Set-Content "$t\LEEME.txt" -Encoding ascii -NoNewline
Compress-Archive "$t\RDR1Coop.asi", "$t\RDR1Coop.ini", "$t\LEEME.txt" "$raiz\RDR1-Coop-$v.zip" -Force
Write-Output "RDR1-Coop-$v.zip"
