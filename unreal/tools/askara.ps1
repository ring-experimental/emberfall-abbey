# plays the fight with Askara at once, with a record of its own:  .\unreal\tools\askara.ps1 [-Diff easy|normal|skilled|hard|master] [-BossHp 3000] [-Width 1920 -Height 1080] [more options of the game]
# every start writes the record anew (level 30, grown weapons, sluices open, dragon alive); the record of the real pilgrimage is never touched
param([ValidateSet('', 'easy', 'normal', 'skilled', 'hard', 'master')][string]$Diff = '', [int]$BossHp = 0, [int]$Width = 1920, [int]$Height = 1080, [string]$Engine = 'D:\Epic Games\UE_5.9', [Parameter(ValueFromRemainingArguments)][string[]]$More)
$ErrorActionPreference = 'Stop'; $Root = Split-Path $PSScriptRoot; $Saved = "$Root\Emberfall\Saved"; $Exe = "$Engine\Engine\Binaries\Win64\UnrealEditor.exe"; $Slot = 'Askara'
if (-not (Test-Path $Exe)) { throw "no Unreal Engine at $Engine (-Engine <folder>)" }
$Utf8 = New-Object Text.UTF8Encoding $false; New-Item -ItemType Directory -Force "$Saved\SaveGames" | Out-Null

$Weapons = 'rustsword', 'lordblade', 'tuner', 'bastard', 'hakon'; $Up = @{}; $Weapons | ForEach-Object { $Up[$_] = 5 }
$Record = [ordered]@{ lit = @('beach', 'gate', 'hub', 'brow', 'miner'); beaten = @('overlord', 'troll', 'stelae', 'odran', 'hakon'); known = @(); owned = $Weapons; did = @('sprint', 'move', 'look', 'use', 'parry', 'guard', 'light', 'crit', 'stab', 'heavy', 'sp', 'rest', 'level', 'roll', 'crouch'); weapon = 'lordblade'; fire = 'miner'; souls = 0
	rec = [ordered]@{ stats = @{ vig = 22; end = 22; str = 22; fai = 22 }; up = $Up; flags = [ordered]@{ hubSeen = 1; nun = 1; monk = 1; veil = 1; stelae = 1; ended = 1; odran = 1; 'c.seen' = 1; 'c.w1' = 1; 'c.w2' = 1; 'c.w3' = 1 }; inv = @{}; quests = @{}; stock = @{}; done = @('main1'); talismans = @('ember', 'saint', 'iron'); spells = @('flame', 'nova', 'bless'); chests = @(); talisman = 'ember'; level = 30; kills = 0; deaths = 0; time = 0; flasks = 7; fpflasks = 5 } }
[IO.File]::WriteAllText("$Saved\SaveGames\emberfall$Slot.json", ($Record | ConvertTo-Json -Depth 6), $Utf8)

# the first time the settings of the real game are taken over: picture, sound, mouse, pad
$Ini = "$Saved\Config\WindowsEditor\GameUserSettings.ini"
if (Test-Path $Ini) { $R = New-Object IO.StreamReader $Ini, $Utf8, $true; $T = $R.ReadToEnd(); $Enc = $R.CurrentEncoding; $R.Close(); if ($T -notmatch "(?m)^\[Emberfall$Slot\]" -and $T -match '(?ms)^\[Emberfall\]\r?\n(.*?)(?=^\[|\z)') { [IO.File]::WriteAllText($Ini, $T.TrimEnd() + "`r`n`r`n[Emberfall$Slot]`r`n" + $Matches[1].TrimEnd() + "`r`n", $Enc) } }

# past the title; the game itself puts the hero into her hall, now and after every death
$Play = "$Saved\askara.txt"; [IO.File]::WriteAllText($Play, "wait 1`ntap Enter`n", $Utf8)
$A = @("`"$Root\Emberfall\Emberfall.uproject`"", '/Game/Emberfall/Maps/Abbey', '-game', '-windowed', "-ResX=$Width", "-ResY=$Height", '-nosplash', "-EmSave=$Slot", '-EmAgain=0/-3/9/3.14', "-EmScript=`"$Play`""); if ($Diff) { $A += "-EmDiff=$Diff" }; if ($BossHp) { $A += "-EmBossHp=$BossHp" }; if ($More) { $A += $More }
Start-Process $Exe -ArgumentList $A
