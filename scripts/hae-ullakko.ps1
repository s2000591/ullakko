# Hakee Ullakkon uusimman onnistuneen Windows-buildin GitHubista ja purkaa sen kansioon
# C:\dev\ullakko (vanha versio korvataan). Asetukset ovat rekisterissä, joten ne säilyvät.
# Vaatii GitHub CLI:n (winget install GitHub.cli) ja kertaalleen: gh auth login
#
# Kaytto:  hae-ullakko.ps1                     main
#          hae-ullakko.ps1 -Haara jokin-haara  muu haara

param(
    [string]$Haara = "main",
    [string]$Kohde = "C:\dev\ullakko"
)

$Repo = "s2000591/ullakko"
$Paketti = "Ullakko-Windows"

$ajo = gh run list -R $Repo -w Build -b $Haara -s success -L 1 --json databaseId,headSha | ConvertFrom-Json
if (-not $ajo) { Write-Host "Ei onnistunutta buildia haarassa $Haara." -ForegroundColor Red; exit 1 }
$runId = $ajo.databaseId
$sha = $ajo.headSha.Substring(0, 7)

$tmp = Join-Path $env:TEMP "ullakko-build"
if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force -ErrorAction Stop }
gh run download $runId -R $Repo -n $Paketti -D $tmp
if ($LASTEXITCODE -ne 0 -or -not (Test-Path (Join-Path $tmp "Ullakko.exe"))) {
    Write-Host "Lataus epaonnistui." -ForegroundColor Red
    exit 1
}

# Kaynnissa oleva Ullakko lukitsee tiedostot: suljetaan se ensin (kysyy tallentamattomista).
$alku = $Kohde.TrimEnd('\') + '\'
$kaynnissa = Get-Process -Name "Ullakko" -ErrorAction SilentlyContinue |
             Where-Object { $_.Path -and $_.Path.StartsWith($alku, [StringComparison]::OrdinalIgnoreCase) }
if ($kaynnissa) {
    Write-Host "Suljetaan kaynnissa oleva Ullakko (tallenna muutokset, jos se kysyy)..." -ForegroundColor Yellow
    $kaynnissa | ForEach-Object { $_.CloseMainWindow() | Out-Null }
    $kaynnissa | ForEach-Object { $_.WaitForExit(60000) | Out-Null }
    if ($kaynnissa | Where-Object { -not $_.HasExited }) {
        Write-Host "Ullakko on yha auki, ei korvata. Sulje se ja aja uudelleen." -ForegroundColor Red
        exit 1
    }
}

if (Test-Path $Kohde) { Remove-Item $Kohde -Recurse -Force -ErrorAction Stop }
New-Item -ItemType Directory -Force -Path (Split-Path $Kohde) | Out-Null
Move-Item $tmp $Kohde -ErrorAction Stop

Write-Host "Valmis: $Kohde\Ullakko.exe ($Haara, $sha, build $runId)" -ForegroundColor Green
$vastaus = Read-Host "Kaynnistetaanko Ullakko nyt? (k/e)"
if ($vastaus -eq "k") { Start-Process (Join-Path $Kohde "Ullakko.exe") }
