# Lo llama publicar.bat. -Origen y -SinAbrir son para probarlo con un repositorio local.
param([string]$Repo, [string]$Origen, [switch]$SinAbrir)
$raiz = Split-Path $PSScriptRoot; Set-Location $raiz
function Orden($f) { & $f; if ($LASTEXITCODE) { Write-Host 'Algo ha fallado: no se sigue.'; exit 1 } }
$h = "$raiz\src\actualizar.h"; $txt = [IO.File]::ReadAllText($h)
$puesto = [regex]::Match($txt, '#define REPOSITORIO "([^"]*)"').Groups[1].Value
if (-not $Repo) { $Repo = $puesto }
if (-not $Repo) {
  $u = (Read-Host 'Tu nombre de usuario de GitHub').Trim()
  $Repo = "$u/RDR1-Coop"
}
if ($Repo -notmatch '^[A-Za-z0-9-]+/[A-Za-z0-9._-]+$') { Write-Host "'$Repo' no vale."; exit 1 }
if (-not $puesto -and -not $SinAbrir) {
  Write-Host "Se abre GitHub: crea el repositorio $($Repo.Split('/')[1]) PUBLICO y vacio (sin README)."
  Start-Process "https://github.com/new?name=$($Repo.Split('/')[1])&visibility=public"
  Read-Host 'Pulsa Intro cuando este creado' | Out-Null
}
if ($puesto -ne $Repo) { [IO.File]::WriteAllText($h, $txt.Replace("#define REPOSITORIO `"$puesto`"", "#define REPOSITORIO `"$Repo`"")) }
Orden { cmd /c .\compilar.bat }
$zip = & "$PSScriptRoot\empaquetar.ps1"; $v = $zip -replace '^RDR1-Coop-|\.zip$', ''
if (-not $Origen) { $Origen = "https://github.com/$Repo.git" }
if (git remote) { Orden { git remote set-url origin $Origen } } else { Orden { git remote add origin $Origen } }
Orden { git add -A }
git diff --cached --quiet; if ($LASTEXITCODE) { Orden { git commit -q -m "Version $v" } }
# Si GitHub creo un README inicial, se une a la historia y manda lo de aqui.
if (git ls-remote --heads origin main) {
  Orden { git fetch -q origin main }
  git merge-base --is-ancestor origin/main HEAD
  if ($LASTEXITCODE) { Orden { git merge -q --allow-unrelated-histories -X ours -m "Une el repositorio de GitHub" origin/main } }
}
Orden { git push -u origin main }
Write-Host "`nCodigo subido. Falta la version descargable: arrastra a la pagina $zip y tambien salida\RDR1Coop.asi (lo usa la actualizacion automatica), y pulsa Publish release."
if (-not $SinAbrir) {
  Start-Process "https://github.com/$Repo/releases/new?tag=v$v&title=RDR1-Coop%20$v"
  Start-Process explorer.exe "/select,`"$raiz\$zip`""
}
exit 0
