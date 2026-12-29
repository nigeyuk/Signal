#Requires -Version 7.0
# Inspect Git's staged snapshot only. Do not modify the index, worktree or hooks.
$ErrorActionPreference = 'Stop'
$state = 'PROJECT_STATE.md'
$marker = '## Ready history'

function Read-History([string]$revision) {
    $lines = @(git show "${revision}:$state")
    if ($LASTEXITCODE -ne 0) { throw "Cannot read ${revision}:$state." }
    $start = [Array]::IndexOf($lines, $marker)
    if ($start -lt 0 -or $start -ne [Array]::LastIndexOf($lines, $marker)) {
        throw "Expected one '$marker' heading in ${revision}:$state."
    }
    $lines | Select-Object -Skip ($start + 1) | Where-Object { $_.Trim().Length -gt 0 }
}

try {
    $root = git rev-parse --show-toplevel
    if ($LASTEXITCODE -ne 0) { throw 'Run from the Signal repository.' }
    Set-Location -LiteralPath $root
    git diff --cached --quiet --no-ext-diff --
    if ($LASTEXITCODE -eq 0) { exit 0 }
    if ($LASTEXITCODE -ne 1) { throw 'Cannot inspect the index.' }
    git diff --cached --quiet --no-ext-diff -- $state
    if ($LASTEXITCODE -ne 1) { throw "Stage an updated $state with the work." }
    $prior = @()
    git rev-parse --verify --quiet HEAD | Out-Null
    if ($LASTEXITCODE -eq 0) {
        $existing = @(git ls-tree --name-only HEAD -- $state)
        if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect HEAD.' }
        if ($existing.Count) { $prior = @(Read-History 'HEAD') }
    }
    $current = @(Read-History '')
    if ($current.Count -le $prior.Count) { throw 'Append a new Ready record.' }
    for ($i = 0; $i -lt $prior.Count; $i++) {
        if ($prior[$i] -cne $current[$i]) { throw 'Preserve earlier Ready records.' }
    }
    if ($current.Count % 5 -ne 0) { throw 'Expected five lines per Ready record.' }
    $ids = @{}
    $fields = 'Scope', 'Evidence', 'Limits', 'Next'
    for ($i = 0; $i -lt $current.Count; $i += 5) {
        if ($current[$i] -cnotmatch '^### Ready: ([A-Za-z0-9][A-Za-z0-9._-]*) \| (\d{4}-\d{2}-\d{2}) \| \S') {
            throw 'Use the Ready heading from the state template.'
        }
        $id = $Matches[1]
        [void][DateTime]::ParseExact($Matches[2], 'yyyy-MM-dd', [Globalization.CultureInfo]::InvariantCulture)
        if ($ids.ContainsKey($id)) { throw "Duplicate Ready ID: $id." }
        $ids[$id] = $true
        for ($n = 0; $n -lt 4; $n++) {
            if ($current[$i + $n + 1] -cnotmatch "^- $($fields[$n]): \S") {
                throw "Missing $($fields[$n]) for $id."
            }
        }
    }
    Write-Output "Signal: staged project state passed; $(($current.Count - $prior.Count) / 5) new record(s)."
    exit 0
} catch {
    [Console]::Error.WriteLine("Signal: $($_.Exception.Message)")
    exit 1
}
