$ErrorActionPreference = "Stop"
$dir = "$env:TEMP\donkey-issue"
New-Item -ItemType Directory -Path $dir -Force | Out-Null
Get-ChildItem $dir -File | Remove-Item -Force

$src = "C:\Users\palaa\code\ida-re\report\ida-pro-reverse-engineering.md"
$lines = Get-Content $src

$header = @"
# IDA Pro 9.3 reverse-engineering spike: complete findings (F1-F237)

Complete record of a reverse-engineering spike on IDA Pro 9.3 (Windows x64) using Ghidra (12.2 and 12.1.4, headless and GhidraMCP) and REA 7.2.0. Nothing is skipped: the full report is split across this issue body and its comments (~318 KB total).

- Target: C:\Program Files\IDA Professional 9.3 (ida.exe, ida.dll, ida32.dll, plugins, clp64.dll, libz3.dll, libclang.dll)
- Tools: REA 7.2.0 (npx rea-agents) on Ghidra 12.2; Ghidra/GhidraMCP 12.1.4; pefile
- REA Evidence IDs: ev_7b8a722ab5d2e573d9715f11a1835071464ab4277ef85a4521c6c021bf4bf394 (ida.exe overview), ev_35174ee7cfcba29cda7a60928e6b77b50185d40fd6a9e0fb53c749beeb7ae703 (function dossier), ev_2801d9207c4b029b44b706fa312c2cac08483fe69f00a6ad60f77027be9ad0a4 (ida.dll exports), ev_d5062baf5509b622b6f6e0c7b2e40224b688bdd91945e27042e0b8da0b264fa6 (ida.dll after an 8 GB-heap 60-minute REA run)
- Known corrections inside the report: F36/F37, F120, F123, F134, F136 (each marked *Correction* in place)
- The 120-worker zerg run zerg-20261222060908 produced 0 outputs (free-model quota); that is stated, not hidden
- Coverage at filing time: ida.exe fully analyzed; 1,100+ of ida.dll's 1,897 exports covered; 18+ ida32.dll comparisons

The full report follows, split into parts.

"@

$parts = @()
$cur = New-Object System.Text.StringBuilder
$limit = 56000
[void]$cur.AppendLine($header)
foreach ($line in $lines) {
    if ($cur.Length + $line.Length + 2 -gt $limit) {
        $parts += $cur.ToString()
        $cur = New-Object System.Text.StringBuilder
        [void]$cur.AppendLine("(report continued, part " + ($parts.Count + 1) + ")")
    }
    [void]$cur.AppendLine($line)
}
if ($cur.Length -gt 0) { $parts += $cur.ToString() }

for ($i = 0; $i -lt $parts.Count; $i++) {
    $p = Join-Path $dir ("part" + ($i + 1) + ".md")
    Set-Content -Path $p -Value $parts[$i] -Encoding utf8 -NoNewline
    Write-Output ("part" + ($i + 1) + ": " + $parts[$i].Length + " chars -> " + $p)
}
