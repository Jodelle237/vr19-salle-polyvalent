# installer-kits.ps1
# Telecharge et installe les kits Nkentseu (Windows x86_64) dans l'ordre de lien,
# du plus dependant au plus fondamental, en verifiant la somme SHA256 de chacun.
#
# Utilisation (dans le dossier du projet) :
#     powershell -ExecutionPolicy Bypass -File .\installer-kits.ps1
#
# Options :
#     -Variante msys2     MinGW GCC / libstdc++ (par defaut)
#     -Variante clang18   Clang 18 / libc++
#     -SansVulkan         NKRenderer et NKRHI sans Vulkan (si le SDK Vulkan n'est pas installe)
#     -Dossier .\Kits     dossier d'installation (par defaut .\Kits)
#     -Refaire            retelecharge meme si le kit est deja la

param(
    [ValidateSet("msys2", "clang18")]
    [string]$Variante = "msys2",
    [string]$Dossier = ".\Kits",
    [switch]$SansVulkan,
    [switch]$Refaire
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$base = "https://github.com/Rihen-Universe/Nkentseu-Kits/releases/download"

if ($Variante -eq "msys2") { $chaine = "msys2-libstdcxx" } else { $chaine = "clang18-libcxx" }

# Dans l'ordre de lien. NKSPIRVCross, NKGLSlang et NKGlad n'ont pas de kit a eux :
# leurs bibliotheques sont dans les kits NKSL et NKRenderer.
$modules = @(
    "NKRenderer", "NKAudio", "NKXR", "NKRHI", "NKMedia", "NKWindow", "NKImage",
    "NKEvent", "NKSerialization", "NKStream", "NKSL", "NKFont", "NKAnima", "NKTime",
    "NKReflection", "NKFileSystem", "NKLogger", "NKThreading", "NKMath",
    "NKContainers", "NKMemory", "NKCore", "NKSPIRVCross", "NKGLSlang", "NKGlad",
    "NKPlatform"
)
$integres = @{
    "NKSPIRVCross" = "NKSL"
    "NKGLSlang"    = "NKSL"
    "NKGlad"       = "NKRenderer"
}

New-Item -ItemType Directory -Force -Path $Dossier | Out-Null
$dossierAbs = (Resolve-Path $Dossier).Path
$temp = Join-Path $env:TEMP "nkkits"
New-Item -ItemType Directory -Force -Path $temp | Out-Null

$n = 0
$total = $modules.Count
foreach ($m in $modules) {
    $n++

    if ($integres.ContainsKey($m)) {
        Write-Host ("[{0}/{1}] {2} : pas de kit a part, inclus dans le kit {3}" -f $n, $total, $m, $integres[$m])
        continue
    }

    if ((Test-Path (Join-Path $dossierAbs $m)) -and -not $Refaire) {
        Write-Host ("[{0}/{1}] {2} : deja installe (utilisez -Refaire pour le remplacer)" -f $n, $total, $m)
        continue
    }

    $version = "1.0.0"
    if ($m -eq "NKXR" -and $Variante -eq "clang18") { $version = "1.1.0" }   # 1.1.0 n'existe qu'en clang18

    $suffixe = "statique"
    if ($SansVulkan -and ($m -eq "NKRenderer" -or $m -eq "NKRHI")) { $suffixe = "sansvulkan-statique" }

    $tag = "{0}-v{1}" -f $m.ToLower(), $version
    $fichier = "{0}-{1}-windows-x86_64-{2}-{3}.zip" -f $m, $version, $chaine, $suffixe
    $zip = Join-Path $temp $fichier

    Write-Host ("[{0}/{1}] {2} {3} : telechargement..." -f $n, $total, $m, $version)
    Invoke-WebRequest -UseBasicParsing -Uri "$base/$tag/$fichier" -OutFile $zip -TimeoutSec 600

    # Verification de la somme SHA256 publiee avec la release.
    $reponseSommes = Invoke-WebRequest -UseBasicParsing -Uri "$base/$tag/SHA256SUMS.txt" -TimeoutSec 60
    $contenuSommes = $reponseSommes.Content
    if ($contenuSommes -is [byte[]]) {
        $contenuSommes = [System.Text.Encoding]::UTF8.GetString($contenuSommes)
    }
    $sommes = $contenuSommes -split "`n"
    $attendu = $null
    foreach ($ligne in $sommes) {
        if ($ligne -match "^(?<hash>[0-9a-fA-F]{64})\s+\*?(?<nom>\S+)\s*$" -and $Matches["nom"] -eq $fichier) {
            $attendu = $Matches["hash"].ToLower()
        }
    }
    if (-not $attendu) { throw "Somme SHA256 introuvable pour $fichier" }
    $obtenu = (Get-FileHash -Algorithm SHA256 -Path $zip).Hash.ToLower()
    if ($obtenu -ne $attendu) { throw "SHA256 different pour $fichier (fichier corrompu, relancez)" }

    if (Test-Path (Join-Path $dossierAbs $m)) { Remove-Item -Recurse -Force (Join-Path $dossierAbs $m) }
    Expand-Archive -Path $zip -DestinationPath $dossierAbs -Force
    Remove-Item $zip
    Write-Host ("            installe dans {0}" -f (Join-Path $dossierAbs $m))
}

Write-Host ""
Write-Host "Termine. Kits installes dans : $dossierAbs"
Write-Host "Pour que Jenga les trouve par leur nom (loadkit(""NKRenderer"") par exemple) :"
Write-Host "    setx JENGA_KITS ""$dossierAbs"""
Write-Host "puis fermez et rouvrez le terminal."
