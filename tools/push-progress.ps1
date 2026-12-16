# Commits and pushes README.md whenever Babel Swipe adds a progress milestone.
# Run from anywhere and leave it open:  powershell -File tools\push-progress.ps1
# Only commits when the progress section is the sole change, so README edits
# of your own are never pushed half-done.
param([int]$Seconds = 30)

Set-Location (Split-Path $PSScriptRoot)
[Console]::OutputEncoding = [Text.Encoding]::UTF8 # read git's output as UTF-8, like the file
$start = '<!-- progress:start -->'; $end = '<!-- progress:end -->'

function Split-Progress([string]$text) {
  $text = ($text -replace "`r`n", "`n").TrimEnd() # git show drops the final newline
  $a = $text.IndexOf($start); $b = $text.IndexOf($end)
  if ($a -lt 0 -or $b -lt $a) { return $null }
  @{ outside = $text.Substring(0, $a) + $text.Substring($b); inside = $text.Substring($a, $b - $a) }
}

Write-Host "Watching README.md progress every $Seconds s. Ctrl+C to stop."
while ($true) {
  $now = Split-Progress ([IO.File]::ReadAllText("$PWD\README.md"))
  $head = Split-Progress ((git show HEAD:README.md) -join "`n")
  if ($now -and $head -and $now.inside -ne $head.inside -and $now.outside -eq $head.outside) {
    $viewed = ([regex]::Matches($now.inside, '(?m)^\| ([\d,]+) \|') | Select-Object -Last 1).Groups[1].Value
    git commit -q -m "docs: progress milestone at $viewed images viewed" -- README.md
    if ($?) { git push -q; if ($?) { Write-Host "$(Get-Date -f T) pushed milestone $viewed" } else { Write-Warning "push failed; will retry with the next milestone" } }
  }
  Start-Sleep $Seconds
}
