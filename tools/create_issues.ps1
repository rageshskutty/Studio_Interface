# Creates one GitHub issue per task card and adds it to the GitHub Project board.
# Run from the repo root on Windows (PowerShell 7+), after the repo is pushed.
#
#   gh auth login                      # once
#   gh auth refresh -s project         # once: adds the Projects scope
#   pwsh tools/create_issues.ps1       # or: -DryRun to only print what it would do
#
param(
    [string]$Repo = "rageshskutty/Studio_Interface",
    [string]$Owner = "rageshskutty",
    [int]$ProjectNumber = 1,
    [switch]$DryRun
)
$ErrorActionPreference = "Stop"

$state = Get-Content "tasks/task_state.json" -Raw | ConvertFrom-Json

# Labels: one per phase plus "task-card"
$phases = $state.tasks | ForEach-Object { $_.phase } | Sort-Object -Unique
foreach ($p in $phases) {
    if ($DryRun) { Write-Host "label phase-$p" }
    else { gh label create "phase-$p" --repo $Repo --color "1d76db" --force | Out-Null }
}
if (-not $DryRun) { gh label create "task-card" --repo $Repo --color "0e8a16" --force | Out-Null }

# Skip cards that already have an issue with the same title
$existing = @()
if (-not $DryRun) {
    $existing = gh issue list --repo $Repo --state all --limit 500 --json title | ConvertFrom-Json | ForEach-Object { $_.title }
}

foreach ($t in $state.tasks) {
    $title = "$($t.id) - $($t.title)"
    if ($existing -contains $title) { Write-Host "skip (exists): $title"; continue }
    $body = "tasks/$($t.card)"
    if ($DryRun) { Write-Host "issue: $title  <- $body  [phase-$($t.phase)]"; continue }
    $url = gh issue create --repo $Repo --title $title --body-file $body --label "phase-$($t.phase)" --label "task-card"
    gh project item-add $ProjectNumber --owner $Owner --url $url | Out-Null
    Write-Host "created + added to board: $url"
}
