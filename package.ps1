# Run from PowerShell, with KEROSENE_SDK pointing at the Kerosene source checkout.
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    & .\build.cmd test
    if ($LASTEXITCODE -ne 0) { throw 'Build or simulation failed.' }
    $version = [regex]::Match((Get-Content -Raw 'src\cheat_deck.cpp'), '#define DECK_VERSION "([0-9.]+)"').Groups[1].Value
    if (-not $version -or !(Get-Content -First 1 'INSTALL.txt').Contains(" $version ")) {
        throw 'Update the installation notes to match DECK_VERSION.'
    }
    $folder = New-Item -ItemType Directory -Force -Path 'dist'
    $name = "CheatDeck-v$version.zip"
    $path = Join-Path $folder.FullName $name
    $payload = [ordered]@{
        'build\CheatDeck.asi' = 'mods/CheatDeck.asi'
        'INSTALL.txt' = 'INSTALL.txt'
        'CHEATS.md' = 'CHEATS.md'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $stream = [IO.File]::Create($path)
    try {
        $zip = [IO.Compression.ZipArchive]::new($stream, [IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($item in $payload.GetEnumerator()) {
                $source = (Resolve-Path -LiteralPath $item.Key).Path
                $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $source, $item.Value)
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }

    $zip = [IO.Compression.ZipFile]::OpenRead($path)
    try {
        if ($zip.Entries.Count -ne $payload.Count) { throw 'Unexpected ZIP contents.' }
        foreach ($item in $payload.GetEnumerator()) {
            $entry = $zip.GetEntry($item.Value).Open()
            try { $actual = (Get-FileHash -InputStream $entry -Algorithm SHA256).Hash }
            finally { $entry.Dispose() }
            if ($actual -ne (Get-FileHash -LiteralPath $item.Key -Algorithm SHA256).Hash) {
                throw "Package verification failed for $($item.Value)."
            }
        }
    } finally { $zip.Dispose() }
    $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $name" | Set-Content -LiteralPath "$path.sha256" -Encoding ASCII
    Write-Output "Verified $path ($hash)"
} finally { Pop-Location }
