param([Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$Exe = (Resolve-Path -LiteralPath $Exe).ProviderPath
$root = (Get-Location).ProviderPath
$work = Join-Path $root ('mpq 测试 ' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null

function Invoke-MpqTest([int]$Expected, [string[]]$Arguments) {
    $output = & $Exe @Arguments 2>&1
    if ($LASTEXITCODE -ne $Expected) {
        throw "Expected $Expected for $Arguments, got $LASTEXITCODE $output"
    }
    return $output
}

Push-Location -LiteralPath $work
try {
    Set-Content -LiteralPath one.txt -Value 'one' -NoNewline
    Set-Content -LiteralPath two.txt -Value 'two' -NoNewline
    $a = '新档案.mpq'
    Invoke-MpqTest 0 @('create', $a)
    Invoke-MpqTest 0 @('add', $a, 'folder/test.txt', 'one.txt')
    $entries = Invoke-MpqTest 0 @('list', $a, '*.txt')
    if ($entries -notcontains 'folder\test.txt') { throw "Bad list: $entries" }
    Invoke-MpqTest 0 @('list', $a, '*.unknown')
    Invoke-MpqTest 1 @('create', $a)
    Invoke-MpqTest 1 @('add', $a, 'folder/test.txt', 'two.txt')
    Invoke-MpqTest 1 @('replace', $a, 'missing', 'one.txt')
    Invoke-MpqTest 1 @('extract', $a, 'folder/test.txt', 'two.txt')
    Invoke-MpqTest 0 @('extract', $a, 'folder/test.txt', 'first.txt')
    if ((Get-Content first.txt -Raw) -ne 'one') { throw 'Original contents changed' }
    Invoke-MpqTest 0 @('replace', $a, 'folder/test.txt', 'two.txt')
    Invoke-MpqTest 0 @('rename', $a, 'folder/test.txt', 'renamed.txt')
    Invoke-MpqTest 0 @('extract', $a, 'renamed.txt', 'second.txt')
    if ((Get-Content second.txt -Raw) -ne 'two') { throw 'Replacement not found' }
    Invoke-MpqTest 0 @('remove', $a, 'renamed.txt')
    Invoke-MpqTest 1 @('extract', $a, 'renamed.txt', 'absent.txt')
    if (Test-Path absent.txt) { throw 'Partial file left behind' }
    Invoke-MpqTest 2 @('unknown')
}
finally {
    Pop-Location
    if ((Split-Path -Parent $work) -eq $root -and (Resolve-Path -LiteralPath $work).ProviderPath -eq $work) {
        if (Get-Command xdel -CommandType Application -ErrorAction SilentlyContinue) {
            xdel -r -- $work
        } else {
            Remove-Item -LiteralPath $work -Recurse -Force
        }
    }
}
