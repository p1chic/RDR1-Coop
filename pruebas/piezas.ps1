# Compila las piezas de prueba a la vez y pasa las unitarias.
$mal = 0
$ps = 'hook','steam','mando','anf','unidad' | ForEach-Object {
  $p = Start-Process cmd.exe "/c .\probar.bat $_ > tmp\$_.txt 2>&1" -WorkingDirectory $PSScriptRoot -WindowStyle Hidden -PassThru; $null = $p.Handle; $p }
foreach ($p in $ps) { $p.WaitForExit(); if ($p.ExitCode) { $mal = 1 } }
'hook','steam','mando','anf','unidad' | ForEach-Object { Get-Content "$PSScriptRoot\tmp\$_.txt" }
Push-Location "$PSScriptRoot\.."; python herramientas\revisar_textos.py; if ($LASTEXITCODE) { $mal = 1 }; Pop-Location
exit $mal
