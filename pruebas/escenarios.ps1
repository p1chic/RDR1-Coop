# Lanza varios "juegos" falsos a la vez y ensena sus registros: por IP, clones y salas de Steam (con Steam y Discord falsos).
$t = Join-Path $PSScriptRoot 'tmp'
# nombre, ini, segundos crash undead radio fase hora, id de Steam falso, guion, sala que pide Discord, orden extra
$casos = @(
  @('anf',     "modo=anfitrion`nclave=x",  '15 0 0 30 0 9'),
  @('inv1',    "modo=invitado`nclave=x",   '15 0 0 25 1 20'),
  @('inv2',    "modo=invitado`nclave=x`nmodelo=700",   '10 0 0 20 2 20'),
  @('intruso', "modo=invitado`nclave=mal", '15 0 0 20 2 20'),
  @('zombi',   "modo=invitado`nclave=x",   '15 0 1 20 3 20'),
  @('fan3',    "modo=fantasma`nfantasmas=3`nretraso=1000", '15 0 0 30 0 9'),
  @('crash',   "modo=fantasma",            '15 1 0 30 0 9'),
  @('sinsteam',"modo=menu",                '6 0 0 30 0 9', 0, "1500 tecla F7`n3000 foto sinsteam"),
  @('S_anf',   "modo=menu", '24 0 0 30 0 9', 101, "1000 tecla F7`n1200 foto principal`n1300 ir Crear`n1500 ir Contra`n1700 escribir oro`n1900 foto crear`n2000 ir Empezar`n4000 ir Invitar`n4200 foto amigos`n4300 ir Berta`n13500 tecla F7`n13700 tecla F7`n14000 foto sala`n14500 ir Ciro`n14800 ir Expulsar`n17500 foto tras_expulsar`n18500 ir Cerrar la partida"),
  @('S_ana',   "modo=menu", '24 0 0 25 1 20', 102, "3000 tecla F7`n3200 ir Buscar`n3700 foto buscar`n3800 ir Partida de Arthur`n4200 escribir mal`n5500 foto clave`n5700 escribir oro`n12000 foto sala"),
  @('S_berta', "modo=menu", '24 0 0 20 2 20', 103, ""),
  @('S_ciro',  "modo=menu`ndiscord_id=123", '24 0 1 20 3 20', 104, "11000 escribir oro`n12500 foto sala", '9101'),
  @('S_anf2',  "modo=menu", '14 0 0 30 0 9', 105, "1000 tecla F7`n1300 ir Crear`n1500 ir Jugadores`n1700 ir Jugadores`n1800 ir Fuego`n1950 foto crear`n2000 ir Empezar"),
  @('M_anf', "modo=anfitrion`npuerto=27960`nclave=m", '24 0 0 30 0 9', $null, $null, $null, $null, 1),
  @('M_inv', "modo=invitado`npuerto=27960`nclave=m", '24 0 0 28 0.6 9', $null, $null, $null, $null, 2),
  @('T_anf', "modo=anfitrion`npuerto=27965`nclave=t", '26 0 0 30 0 9', $null, $null, $null, $null, 1),
  @('T_inv', "modo=invitado`npuerto=27965`nclave=t", '24 0 0 28 0.6 9', $null, $null, $null, $null, 7),
  @('R_anf', "modo=menu", '26 0 0 1.2 0 9', 107, "1000 tecla F7`n1300 ir Crear`n1600 ir Empezar`n2200 foto sala`n2500 tecla F7`n16000 foto a`n17000 foto b`n17800 foto c`n18600 foto d`n19500 foto e", '', '', 1),
  @('F_anf', "modo=anfitrion`npuerto=27970`nclave=f`nfuego_amigo=1", '22 0 0 1.2 0 9', $null, $null, $null, $null, 3),
  @('F_inv', "modo=invitado`npuerto=27970`nclave=f", '22 0 0 1.2 0.05 9', $null, $null, $null, $null, 4),
  @('N_anf', "modo=anfitrion`npuerto=27980`nclave=n", '18 0 0 1.2 0 9', $null, $null, $null, $null, 5),
  @('N_inv', "modo=invitado`npuerto=27980`nclave=n", '18 0 0 1.2 0.05 9', $null, $null, $null, $null, 6),
  @('S_raton', "modo=menu`nidioma=en`nrepositorio=ana/RDR1-Coop`ndiscord_id=123", '11 0 0 30 0 9', 110, "900 clic`n1000 tecla F7`n1300 foto teclado`n1500 raton 0.2 0.330`n1900 foto encima`n2000 clic`n2400 foto personajes`n2500 rueda -120`n2600 rueda -120`n2700 rueda -120`n3000 foto rueda`n3100 clicder`n3400 raton 0.2 0.372`n3500 clic`n3900 foto frances`n4000 raton 0.7 0.7`n4100 clic`n4400 clicder`n4700 clic`n5000 foto cerrado", '1', '', '', '99.1.0'),
  @('U_raton', "modo=menu`nidioma=de`nrepositorio=ana/RDR1-Coop`ndiscord_id=123", '14 0 1 30 0 9', 111, "1000 tecla F7`n1500 raton 0.2 0.246`n1900 foto undead`n2000 clic`n2500 foto crear`n5200 recarga`n6000 herir 100`n6300 herir 100`n6900 tiro`n7200 matar 100`n7500 matar 111`n7800 ajeno 101`n8100 tiro", '0', '', 1, '0.0.1'),
  @('S_modelo',"modo=menu`nidioma=es", '19 0 0 30 0 9', 112, "1000 tecla F7`n1300 ir Tu personaje`n1600 ir Landon`n1900 foto modelo`n2200 tecla F7`n6500 tecla F7`n6800 ir Tu personaje`n7100 ir Bonnie`n7300 tecla F7`n10000 tecla F7`n10300 ir Tu personaje`n10600 ir Verme`n10900 tecla F7"),
  @('A_bien', "modo=menu`nidioma=es", '7 0 0 30 0 9', 113, "1000 tecla F7`n5000 foto menu", '', '', '', '9.9.0'),
  @('A_huella', "modo=menu`nidioma=es", '7 0 0 30 0 9', 114, "1000 tecla F7`n5000 foto menu", '', '', '', '9.9.0'),
  @('A_version', "modo=menu`nidioma=es", '7 0 0 30 0 9', 115, "1000 tecla F7`n5000 foto menu", '', '', '', '9.9.0'),
  @('A_corto', "modo=menu`nidioma=es", '7 0 0 30 0 9', 116, "1000 tecla F7`n5000 foto menu", '', '', '', '9.9.0'),
  @('A_apagado', "modo=menu`nidioma=es`nactualizar=0", '7 0 0 30 0 9', 117, "1000 tecla F7`n5000 foto menu", '', '', '', '9.9.0'),
  @('S_mando', "modo=menu", '8 0 0 30 0 9', 109, "1000 mando C0`n1100 mando 0`n1400 foto abre`n1500 mando 1000`n1600 mando 0`n1900 foto crear`n2000 mando 2000`n2100 mando 0`n2400 foto vuelve`n2500 mando 2`n3300 mando 0`n3400 foto baja`n3500 mando 2000`n3600 mando 0`n3900 foto cierra"),
  @('S_linea', "modo=menu", '10 0 0 25 1 20', 106, "4500 tecla F7`n4800 foto sala`n5000 ir Tu personaje`n5300 foto personajes`n5500 ir Bonnie`n6000 foto elegido", '', '+connect_lobby 9105'),
  @('R_inv', "modo=menu", '20 0 0 1.2 0.05 9', 108, "12500 foto a`n13500 foto b`n14300 foto c`n15000 foto d`n17000 tecla F7`n17300 foto sala", '', '+connect_lobby 9107', 2))
$nombres = @{101='Arthur';102='Ana';103='Berta <b>';104='Ciro';105='Dutch';106='Elena';107='Marston';108='Bonnie';109='Mando';110='Sadie';111='Karl';112='Nora';113='Aa';114='Ab';115='Ac';116='Ad';117='Ae'}
$ps = foreach ($c in $casos) {
  $d = Join-Path $t "esc\$($c[0])"; New-Item -ItemType Directory -Force $d | Out-Null
  Get-ChildItem $d -Filter *.txt | Remove-Item; Remove-Item "$d\RDR1Coop.log","$d\steam_api64.dll" -ErrorAction SilentlyContinue
  Remove-Item "$d\xinput1_4.dll" -ErrorAction SilentlyContinue; if ($c[0] -eq 'S_mando') { Copy-Item "$t\xinput1_4.dll" $d }
  Copy-Item "$t\anfitrion.exe","$t\ScriptHookRDR.dll","$PSScriptRoot\..\salida\RDR1Coop.asi" $d -Force
  $env:MUNDO = if ($c.Count -gt 7) { [string]$c[7] } else { '' }
  if ($null -ne $c[3]) { Copy-Item "$t\steam_api64.dll" $d; if ($c[4]) { Set-Content "$d\guion.txt" $c[4] -Encoding ascii } }
  Set-Content "$d\RDR1Coop.ini" "[coop]`n$($c[1])`npuerto=27955" -Encoding ascii
  $env:FALSO_ID = [string]$c[3]; $env:FALSO_NOMBRE = $nombres[[int]$c[3]]
  $env:DISCORD_SALA = $c[5]; $env:RDR1COOP_PRUEBA_DISCORD = if ($c[5]) { "falso-$PID-$($c[0])-" } else { $null }
  $env:API_VERSION = $c[8]; $env:RDR1COOP_PRUEBA_API = if ($c.Count -gt 8) { [string](27990 + $c[3] % 10) } else { $null }
  $env:API_SHA = $env:API_TAM = $null; Remove-Item "$d\RDR1Coop.anterior","$d\RDR1Coop.nueva","$d\nuevo.bin" -ErrorAction SilentlyContinue
  if ($c[0] -like 'A_*') {
    $lat = [Text.Encoding]::GetEncoding(28591); $x = $lat.GetString([IO.File]::ReadAllBytes("$d\RDR1Coop.asi"))
    if ($c[0] -ne 'A_version') { $x = $x -replace 'RDR1COOP_VERSION=\d+\.\d+\.\d+;', 'RDR1COOP_VERSION=9.9.0;' }
    [IO.File]::WriteAllBytes("$d\nuevo.bin", $lat.GetBytes($x)); $env:API_TAM = [string]$x.Length
    $env:API_SHA = (Get-FileHash "$d\nuevo.bin").Hash.ToLower()
    if ($c[0] -eq 'A_huella') { $env:API_SHA = 'ab' * 32 }
    if ($c[0] -eq 'A_corto') { [IO.File]::WriteAllBytes("$d\nuevo.bin", $lat.GetBytes($x.Substring(0, 200000))) }
  }
  if ($c[0] -eq 'S_linea') { Start-Sleep -Milliseconds 3500 }
  $p = Start-Process "$d\anfitrion.exe" "$($c[2]) $($c[6])".Trim() -WorkingDirectory $d -WindowStyle Hidden -PassThru; $null = $p.Handle
  ,@($c[0], $p, $d)
}
foreach ($x in $ps) {
  $null = $x[1].WaitForExit(35000)
  "===== $($x[0]) salida=$($x[1].ExitCode) $(Get-Content "$($x[2])\fin.txt" -ErrorAction SilentlyContinue) $(Get-Content "$($x[2])\guion_mal.txt" -ErrorAction SilentlyContinue)"
  Get-Content "$($x[2])\RDR1Coop.log" -Encoding utf8 | Where-Object { $_ -notmatch 'script registrado|script en marcha|====|SONDA|creando modelo' }
}
$env:API_SHA = $env:API_TAM = $null
foreach ($x in $ps | Where-Object { $_[0] -like 'A_*' }) {
  $d = $x[2]; $ori = (Get-FileHash "$PSScriptRoot\..\salida\RDR1Coop.asi").Hash; $hay = (Get-FileHash "$d\RDR1Coop.asi").Hash; $nue = (Get-FileHash "$d\nuevo.bin").Hash
  $bien = if ($x[0] -eq 'A_bien') { $hay -eq $nue -and $hay -ne $ori -and (Get-FileHash "$d\RDR1Coop.anterior").Hash -eq $ori } else { $hay -eq $ori -and -not (Test-Path "$d\RDR1Coop.anterior") }
  "ACTUALIZAR $($x[0]) $(if ($bien -and -not (Test-Path "$d\RDR1Coop.nueva")) { 'bien' } else { 'FALLO' })"
}
