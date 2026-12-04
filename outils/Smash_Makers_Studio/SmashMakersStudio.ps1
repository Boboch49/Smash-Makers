# =====================================================================
#  SMASH MAKERS STUDIO - reglages, tests et compilation .bin (SKR + ESP32)
#  Rien d'autre a telecharger : PlatformIO s'installe tout seul au premier lancement (Internet requis).
# =====================================================================
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()
$inv = [System.Globalization.CultureInfo]::InvariantCulture

$script:Root   = $PSScriptRoot
function First-Project($candidates) {
  foreach ($c in $candidates) { $f = [System.IO.Path]::GetFullPath($c); if (Test-Path (Join-Path $f 'platformio.ini')) { return $f } }
  return $null
}
# Sources cherchees a cote du Studio (SKR, ESP32) ou dans le depot GitHub (SKR\source, ESP32\source)
$script:SkrDir = First-Project @((Join-Path $script:Root 'SKR'), (Join-Path $script:Root '..\..\SKR\source'))
$script:EspDir = First-Project @((Join-Path $script:Root 'ESP32'), (Join-Path $script:Root '..\..\ESP32\source'))
$script:OutDir = Join-Path $script:Root 'Sorties'
$script:ToolsDir = Join-Path $script:Root 'outils'
$script:CfgFile = Join-Path $script:Root 'studio_reglages.json'
$script:LogFile = Join-Path $env:TEMP 'smash_studio_build.log'
function Resolve-Pio {
  foreach ($c in @((Join-Path $script:ToolsDir 'python\Scripts\pio.exe'), (Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'))) {
    if (Test-Path $c) { $script:Pio = $c; return $true }
  }
  $g = Get-Command pio.exe -ErrorAction SilentlyContinue
  if ($g) { $script:Pio = $g.Source; return $true }
  $script:Pio = Join-Path $script:ToolsDir 'python\Scripts\pio.exe'
  return $false
}
[void](Resolve-Pio)
New-Item -ItemType Directory -Force -Path $script:OutDir | Out-Null

# ---------------- reglages ----------------
$script:Cfg = [ordered]@{
  menuSteps = 40; menuInvert = 0
  sensJ1 = 16; sensJ2 = 16; revJ1 = 0; revJ2 = 0
  speed = 22000; accel = 24000
  matchTarget = 11; setsToWin = 2
  travelXmm = 550.0; travelYmm = 663.7375
  audioMaster = 65; audioCodec = 85
  okMenu = $false; okEnc = $false
  lang = ''
  topMost = 1
  espSd = 1
  autoSd = 0
}
function Load-Cfg {
  if (Test-Path $script:CfgFile) {
    try {
      $j = Get-Content $script:CfgFile -Raw | ConvertFrom-Json
      foreach ($k in @($script:Cfg.Keys)) { if ($null -ne $j.$k) { $script:Cfg[$k] = $j.$k } }
    } catch {}
  }
}
function Save-Cfg { ($script:Cfg | ConvertTo-Json) | Set-Content -Path $script:CfgFile -Encoding UTF8 }
function Fmt([double]$v) { $v.ToString('0.####', $inv) }

# ---------------- langues (dossier langues\xx.json) ----------------
$script:LangList = [ordered]@{ fr='Français'; en='English'; es='Español'; de='Deutsch'; it='Italiano'; pt='Português'; nl='Nederlands'; pl='Polski'; tr='Türkçe'; ru='Русский' }
function Get-LangCode {
  $c = [string]$script:Cfg.lang
  if ($c -and $script:LangList.Contains($c)) { return $c }
  $two = [System.Globalization.CultureInfo]::CurrentUICulture.TwoLetterISOLanguageName
  if ($script:LangList.Contains($two)) { return $two }
  return 'en'
}
function Read-LangFile([string]$code) {
  $f = Join-Path $script:Root ('langues\' + $code + '.json')
  if (Test-Path $f) { try { return (Get-Content $f -Raw -Encoding UTF8 | ConvertFrom-Json) } catch {} }
  return $null
}
function T([string]$k, $a = $null) {
  $s = $null
  if ($script:Lng) { $s = $script:Lng.$k }
  if (-not $s -and $script:LFr) { $s = $script:LFr.$k }
  if (-not $s) { $s = $k }
  if ($null -ne $a) { $s = $s -f $a }
  return $s
}
Load-Cfg
$script:LangCode = Get-LangCode
$script:LFr = Read-LangFile 'fr'
$script:Lng = if ($script:LangCode -eq 'fr') { $script:LFr } else { Read-LangFile $script:LangCode }

function Get-SkrFlags {
  $c = $script:Cfg
  $tx = [int][math]::Round([double]$c.travelXmm * 80)
  $ty = [int][math]::Round([double]$c.travelYmm * 80)
  "-DMENU_ENC_STEPS=$($c.menuSteps) -DMENU_ENC_INVERT=$($c.menuInvert) -DENCODER_SENSITIVITY_J1=$($c.sensJ1) -DENCODER_SENSITIVITY_J2=$($c.sensJ2) " +
  "-DENCODER_REVERSE_J1=$($c.revJ1) -DENCODER_REVERSE_J2=$($c.revJ2) -DGAME_SPEED=$($c.speed) -DGAME_ACCEL=$($c.accel) " +
  "-DMATCH_TARGET=$($c.matchTarget) -DMATCH_SETS_TO_WIN=$($c.setsToWin) -DTRAVEL_STEPS=$tx -DTRAVEL_Y_STEPS=$ty"
}
function Get-EspFlags { "-DAUDIO_MASTER_VOLUME=$($script:Cfg.audioMaster) -DAUDIO_CODEC_VOLUME=$($script:Cfg.audioCodec)" }

# ---------------- fenetre ----------------
$form = New-Object System.Windows.Forms.Form
$form.Text = 'Smash Makers Studio - Arcade Makers - 04/12/2026'
$wa = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$form.AutoScroll = $true
$form.AutoScrollMinSize = New-Object System.Drawing.Size(975, 785)
$form.ClientSize = New-Object System.Drawing.Size([math]::Min(980, $wa.Width - 20), [math]::Min(790, $wa.Height - 60))
$form.MinimumSize = New-Object System.Drawing.Size(560, 420)
$form.StartPosition = 'CenterScreen'
$form.Font = New-Object System.Drawing.Font('Segoe UI', 9)


# ---------------- en-tete : logo Arcade Makers + date de creation ----------------
$script:CreationDate = '04/12/2026'
$hdr = New-Object System.Windows.Forms.Panel
$hdr.Dock = 'Top'; $hdr.Height = 68; $hdr.BackColor = [System.Drawing.Color]::FromArgb(20,24,38)
$form.Controls.Add($hdr)
$logoFile = $null
foreach ($n in 'logo_arcade_makers.png','logo_arcade_makers.jpg','logo_arcade_makers.jpeg','logo_arcade_makers.gif','logo.png','logo.jpg') {
  $c = Join-Path $script:Root $n; if (Test-Path $c) { $logoFile = $c; break }
}
$logoOk = $false
if ($logoFile) {
  try {
    $bytes = [System.IO.File]::ReadAllBytes($logoFile)
    $ms = New-Object System.IO.MemoryStream(,$bytes)
    $pic = New-Object System.Windows.Forms.PictureBox
    $pic.Image = [System.Drawing.Image]::FromStream($ms)
    $pic.SizeMode = 'Zoom'; $pic.Location = '12,6'; $pic.Size = '150,56'; $pic.BackColor = 'Transparent'
    $hdr.Controls.Add($pic); $logoOk = $true
    try { $bmp = New-Object System.Drawing.Bitmap($pic.Image); $form.Icon = [System.Drawing.Icon]::FromHandle($bmp.GetHicon()) } catch {}
  } catch {}
}
if (-not $logoOk) {
  $lg = New-Object System.Windows.Forms.Label
  $lg.Text = 'ARCADE MAKERS'; $lg.Location = '12,10'; $lg.Size = '170,48'
  $lg.Font = New-Object System.Drawing.Font('Consolas', 15, [System.Drawing.FontStyle]::Bold)
  $lg.ForeColor = [System.Drawing.Color]::FromArgb(230,40,40); $lg.TextAlign = 'MiddleLeft'
  $hdr.Controls.Add($lg)
}
$ht = New-Object System.Windows.Forms.Label
$ht.Text = 'Smash Makers Studio'; $ht.Location = '190,8'; $ht.Size = '500,30'
$ht.Font = New-Object System.Drawing.Font('Segoe UI', 16, [System.Drawing.FontStyle]::Bold); $ht.ForeColor = [System.Drawing.Color]::White
$hdr.Controls.Add($ht)
$hd = New-Object System.Windows.Forms.Label
$hd.Text = (T 'hdr_sub' $script:CreationDate)
$hd.Location = '192,40'; $hd.Size = '570,20'; $hd.ForeColor = [System.Drawing.Color]::FromArgb(255,200,60)
$hdr.Controls.Add($hd)

$lblLang = New-Object System.Windows.Forms.Label
$lblLang.Text = (T 'hdr_lang'); $lblLang.Location = '770,3'; $lblLang.Size = '170,16'; $lblLang.ForeColor = [System.Drawing.Color]::White
$lblLang.Anchor = 'Top,Right'
$hdr.Controls.Add($lblLang)
$cmbLang = New-Object System.Windows.Forms.ComboBox; $cmbLang.DropDownStyle = 'DropDownList'
$cmbLang.Location = '770,20'; $cmbLang.Size = '170,24'
foreach ($k in $script:LangList.Keys) { [void]$cmbLang.Items.Add([string]$script:LangList[$k]) }
$cmbLang.SelectedIndex = [array]::IndexOf(@($script:LangList.Keys), $script:LangCode)
$cmbLang.Add_SelectedIndexChanged({
  $code = @($script:LangList.Keys)[$cmbLang.SelectedIndex]
  if ($code -and $code -ne $script:LangCode) { $script:Cfg.lang = $code; Save-Cfg; $script:Restart = $true; $form.Close() }
})
$cmbLang.Anchor = 'Top,Right'
$hdr.Controls.Add($cmbLang)
$chkTop = New-Object System.Windows.Forms.CheckBox
$chkTop.Text = (T 'chk_top'); $chkTop.Location = '770,45'; $chkTop.Size = '195,20'; $chkTop.ForeColor = [System.Drawing.Color]::White
$chkTop.Checked = ([int]$script:Cfg.topMost -eq 1)
$form.TopMost = $chkTop.Checked
$chkTop.Add_CheckedChanged({ $form.TopMost = $chkTop.Checked; $script:Cfg.topMost = [int]$chkTop.Checked; Save-Cfg })
$chkTop.Anchor = 'Top,Right'
$hdr.Controls.Add($chkTop)

$tabs = New-Object System.Windows.Forms.TabControl
$tabs.Location = '10,74'; $tabs.Size = '945,340'; $tabs.Anchor = 'Top,Left,Right'
$form.Controls.Add($tabs)

function New-Tab($title) { $t = New-Object System.Windows.Forms.TabPage; $t.Text = $title; $t.AutoScroll = $true; $tabs.TabPages.Add($t); $t }
function New-Label($parent, $text, $x, $y, $w = 300, $h = 20) {
  $l = New-Object System.Windows.Forms.Label; $l.Text = $text; $l.Location = New-Object System.Drawing.Point($x, $y)
  $l.Size = New-Object System.Drawing.Size($w, $h); $parent.Controls.Add($l); $l
}
function New-Num($parent, $x, $y, $min, $max, $dec, $val) {
  $n = New-Object System.Windows.Forms.NumericUpDown; $n.Location = New-Object System.Drawing.Point($x, $y)
  $n.Size = New-Object System.Drawing.Size(90, 22); $n.DecimalPlaces = $dec; $n.Minimum = $min; $n.Maximum = $max
  $n.Value = [decimal][math]::Min([math]::Max([double]$val, [double]$min), [double]$max); $parent.Controls.Add($n); $n
}
function New-Chk($parent, $text, $x, $y, $w, $checked) {
  $c = New-Object System.Windows.Forms.CheckBox; $c.Text = $text; $c.Location = New-Object System.Drawing.Point($x, $y)
  $c.Size = New-Object System.Drawing.Size($w, 22); $c.Checked = [bool]$checked; $parent.Controls.Add($c); $c
}
$script:Btns = New-Object System.Collections.ArrayList
function New-Btn($parent, $text, $x, $y, $w, $h, $handler) {
  $b = New-Object System.Windows.Forms.Button; $b.Text = $text; $b.Location = New-Object System.Drawing.Point($x, $y)
  $b.Size = New-Object System.Drawing.Size($w, $h); $b.Add_Click($handler); $parent.Controls.Add($b); [void]$script:Btns.Add($b); $b
}

Load-Cfg

# ---------------- onglet Reglages SKR ----------------
$tR = New-Tab (T 'tab_settings')
New-Label $tR (T 'sec_enc') 10 8 300 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_sensJ1') 10 32 330 | Out-Null
$nSensJ1 = New-Num $tR 345 30 1 100 0 $script:Cfg.sensJ1
New-Label $tR (T 'lbl_sensJ2') 450 32 160 | Out-Null
$nSensJ2 = New-Num $tR 615 30 1 100 0 $script:Cfg.sensJ2
$cRevJ1 = New-Chk $tR (T 'chk_revJ1') 10 60 360 ($script:Cfg.revJ1 -eq 1)
$cRevJ2 = New-Chk $tR (T 'chk_revJ2') 450 60 360 ($script:Cfg.revJ2 -eq 1)
New-Label $tR (T 'lbl_menuSteps') 10 92 330 | Out-Null
$nMenuSteps = New-Num $tR 345 90 5 300 0 $script:Cfg.menuSteps
$cMenuInv = New-Chk $tR (T 'chk_menuInv') 450 90 420 ($script:Cfg.menuInvert -eq 1)

New-Label $tR (T 'sec_speed') 10 128 300 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_speed') 10 152 330 | Out-Null
$nSpeed = New-Num $tR 345 150 100 30000 0 $script:Cfg.speed
New-Label $tR (T 'lbl_accel') 450 152 200 | Out-Null
$nAccel = New-Num $tR 655 150 500 24000 0 $script:Cfg.accel

New-Label $tR (T 'sec_len') 10 188 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_tx') 10 212 330 | Out-Null
$nTx = New-Num $tR 345 210 100 1000 2 $script:Cfg.travelXmm
New-Label $tR (T 'lbl_ty') 450 212 200 | Out-Null
$nTy = New-Num $tR 655 210 100 1200 2 $script:Cfg.travelYmm
$lw = New-Label $tR (T 'lbl_warn') 10 238 900
$lw.ForeColor = [System.Drawing.Color]::DarkRed

New-Label $tR (T 'sec_match') 10 268 300 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_points') 10 292 330 | Out-Null
$nTarget = New-Num $tR 345 290 3 30 0 $script:Cfg.matchTarget
New-Label $tR (T 'lbl_sets') 450 292 200 | Out-Null
$nSets = New-Num $tR 655 290 1 5 0 $script:Cfg.setsToWin

# ---------------- onglet Son ESP32 ----------------
$tS = New-Tab (T 'tab_sound')
New-Label $tS (T 'lbl_vol') 10 20 330 | Out-Null
$nAudM = New-Num $tS 345 18 0 100 0 $script:Cfg.audioMaster
New-Label $tS (T 'lbl_codec') 10 52 330 | Out-Null
$nAudC = New-Num $tS 345 50 0 100 0 $script:Cfg.audioCodec
New-Label $tS (T 'lbl_soundnote') 10 90 900 | Out-Null

function Read-UiToCfg {
  $c = $script:Cfg
  $c.sensJ1 = [int]$nSensJ1.Value; $c.sensJ2 = [int]$nSensJ2.Value
  $c.revJ1 = [int]$cRevJ1.Checked; $c.revJ2 = [int]$cRevJ2.Checked
  $c.menuSteps = [int]$nMenuSteps.Value; $c.menuInvert = [int]$cMenuInv.Checked
  $c.speed = [int]$nSpeed.Value; $c.accel = [int]$nAccel.Value
  $c.travelXmm = [double]$nTx.Value; $c.travelYmm = [double]$nTy.Value
  $c.matchTarget = [int]$nTarget.Value; $c.setsToWin = [int]$nSets.Value
  $c.audioMaster = [int]$nAudM.Value; $c.audioCodec = [int]$nAudC.Value
  if ($cEspSd) { $c.espSd = [int]$cEspSd.Checked }
  if ($cAutoSd) { $c.autoSd = [int]$cAutoSd.Checked }
  Save-Cfg
}

# ---------------- zone de log + barre du bas ----------------
$txtLog = New-Object System.Windows.Forms.TextBox
$txtLog.Multiline = $true; $txtLog.ReadOnly = $true; $txtLog.ScrollBars = 'Vertical'
$txtLog.Font = New-Object System.Drawing.Font('Consolas', 9)
$txtLog.BackColor = [System.Drawing.Color]::Black; $txtLog.ForeColor = [System.Drawing.Color]::LightGray
$txtLog.Location = '10,551'; $txtLog.Size = '945,190'; $txtLog.Anchor = 'Top,Bottom,Left,Right'
$form.Controls.Add($txtLog)

$lblStatus = New-Object System.Windows.Forms.Label
$lblStatus.Anchor = 'Top,Left,Right'; $lblStatus.Location = '10,416'; $lblStatus.Size = '945,24'; $lblStatus.Font = New-Object System.Drawing.Font('Segoe UI', 10, [System.Drawing.FontStyle]::Bold)
$lblStatus.Text = (T 'status_ready'); $form.Controls.Add($lblStatus)

$lblErr = New-Object System.Windows.Forms.Label
$lblErr.Location = '10,444'; $lblErr.Size = '640,18'
$lblErr.Text = (T 'lbl_err')
$form.Controls.Add($lblErr)
$lstErr = New-Object System.Windows.Forms.ListBox
$lstErr.Anchor = 'Top,Left,Right'; $lstErr.Location = '10,464'; $lstErr.Size = '945,82'; $lstErr.HorizontalScrollbar = $true
$lstErr.Font = New-Object System.Drawing.Font('Consolas', 9)
$form.Controls.Add($lstErr)
$script:ErrItems = New-Object System.Collections.ArrayList
$script:Hints = @(
  @('not declared in this scope', (T 'hint_0')),
  @("expected ';'", (T 'hint_1')),
  @('expected .* before', (T 'hint_2')),
  @('undefined reference', (T 'hint_3')),
  @('multiple definition', (T 'hint_4')),
  @('redefined', (T 'hint_5')),
  @('No such file or directory', (T 'hint_6')),
  @('overflowed', (T 'hint_7')),
  @('invalid conversion|cannot convert', (T 'hint_8')),
  @('has no member', (T 'hint_9')),
  @('HTTPError|ConnectionError|Could not resolve|getaddrinfo|Max retries', (T 'hint_10')),
  @('UnknownPackage|Unknown development platform|Could not install', (T 'hint_11'))
)
function Get-Hint([string]$m) {
  foreach ($h in $script:Hints) { if ($m -match $h[0]) { return $h[1] } }
  return (T 'hint_default')
}
function Open-At($file, $line) {
  if (-not (Test-Path $file)) { return }
  $code = Get-Command code.cmd, code -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($code) { Start-Process -FilePath $code.Source -ArgumentList '-g', ('"{0}:{1}"' -f $file, $line) -WindowStyle Hidden }
  else { Start-Process notepad.exe -ArgumentList ('"{0}"' -f $file); $lblStatus.Text = (T 'notepad_open' $line); $lblStatus.ForeColor = [System.Drawing.Color]::DarkOrange }
}
function Show-Errors([string]$text, [bool]$failed) {
  $lstErr.Items.Clear(); $script:ErrItems.Clear()
  if (-not $failed) { [void]$lstErr.Items.Add((T 'err_none')); [void]$script:ErrItems.Add($null); return }
  $seen = @{}
  $rx = [regex]'(?m)^(?<file>(?:[A-Za-z]:)?[^:\r\n]+?\.(?:cpp|c|h|hpp|ino|ini)):(?<line>\d+)(?::\d+)?:\s*(?:fatal )?error:\s*(?<msg>.+?)\s*$'
  foreach ($m in $rx.Matches($text)) {
    $f = $m.Groups['file'].Value.Trim(); $ln = [int]$m.Groups['line'].Value; $msg = $m.Groups['msg'].Value
    $key = "$f|$ln|$msg"; if ($seen.ContainsKey($key)) { continue }; $seen[$key] = 1
    $full = if ([System.IO.Path]::IsPathRooted($f)) { $f } else { Join-Path $script:BuildDir $f }
    $rel = $f; if ($full.StartsWith($script:BuildDir, [StringComparison]::OrdinalIgnoreCase)) { $rel = $full.Substring($script:BuildDir.Length).TrimStart('\') }
    [void]$lstErr.Items.Add(((T 'fmt_errline') -f $rel, $ln, $msg, (Get-Hint $msg)))
    [void]$script:ErrItems.Add(@{ File = $full; Line = $ln })
    if ($lstErr.Items.Count -ge 25) { break }
  }
  foreach ($m in ([regex]'(?m)(undefined reference to .+?)\s*$').Matches($text)) {
    $msg = $m.Groups[1].Value; if ($seen.ContainsKey($msg)) { continue }; $seen[$msg] = 1
    [void]$lstErr.Items.Add(((T 'fmt_link') -f $msg, (Get-Hint 'undefined reference'))); [void]$script:ErrItems.Add($null)
    if ($lstErr.Items.Count -ge 30) { break }
  }
  if ($lstErr.Items.Count -eq 0) {
    foreach ($m in ([regex]'(?m)^\s*(?:\*\*\* )?(?:Error|ERROR|Fatal error): (.+?)\s*$').Matches($text)) {
      $msg = $m.Groups[1].Value
      [void]$lstErr.Items.Add(('{0}  =>  {1}' -f $msg, (Get-Hint $msg))); [void]$script:ErrItems.Add($null)
      if ($lstErr.Items.Count -ge 10) { break }
    }
  }
  if ($lstErr.Items.Count -eq 0) { [void]$lstErr.Items.Add((T 'err_unknown')); [void]$script:ErrItems.Add($null) }
}
$lstErr.Add_DoubleClick({
  $i = $lstErr.SelectedIndex
  if ($i -ge 0 -and $i -lt $script:ErrItems.Count -and $script:ErrItems[$i]) { Open-At $script:ErrItems[$i].File $script:ErrItems[$i].Line }
})
$btnRep = New-Object System.Windows.Forms.Button
$btnRep.Text = (T 'btn_report'); $btnRep.Location = '735,441'; $btnRep.Size = '220,22'; $btnRep.Anchor = 'Top,Right'
$btnRep.Add_Click({
  $t = ($lstErr.Items | ForEach-Object { $_ }) -join "`r`n"
  [System.Windows.Forms.Clipboard]::SetText((T 'rep_env' $script:BuildEnv) + "`r`n" + $t + "`r`n`r`n" + (T 'rep_log') + "`r`n" + $txtLog.Text)
  $lblStatus.Text = (T 'status_report'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
})
$form.Controls.Add($btnRep)

New-Label $form (T 'lbl_sd') 10 752 70 | Out-Null
$cmbSd = New-Object System.Windows.Forms.ComboBox; $cmbSd.DropDownStyle = 'DropDownList'
$cmbSd.Location = '80,749'; $cmbSd.Size = '200,24'; $form.Controls.Add($cmbSd)
function Refresh-Sd {
  $cmbSd.Items.Clear()
  try {
    Get-CimInstance Win32_LogicalDisk | Where-Object { $_.DriveType -eq 2 } | ForEach-Object {
      [void]$cmbSd.Items.Add(('{0} {1}' -f $_.DeviceID, $_.VolumeName))
    }
  } catch {}
  if ($cmbSd.Items.Count -gt 0) { $cmbSd.SelectedIndex = 0 }
}
$script:LastBin = $null
$script:LastEspBin = $null
$script:LastTarget = $null
function Do-CopySd {
  if (-not $script:LastBin -or -not (Test-Path $script:LastBin)) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nobin'), 'SD') | Out-Null; return }
  if ($cmbSd.SelectedItem -eq $null) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nosd'), 'SD') | Out-Null; return }
  $drive = ([string]$cmbSd.SelectedItem).Substring(0, 2)
  $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_copyq' @($script:LastBin, $drive)), (T 'title_sd'), 'YesNo', 'Question')
  if ($r -ne 'Yes') { return }
  try { Copy-Item $script:LastBin (Join-Path "$drive\" 'firmware.bin') -Force; $lblStatus.Text = (T 'status_copied' $drive); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen }
  catch { $lblStatus.Text = (T 'status_copyfail' $_.Exception.Message); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed }
}
function Do-CopyEspSd {
  if (-not $script:LastEspBin -or -not (Test-Path $script:LastEspBin)) { [System.Windows.Forms.MessageBox]::Show((T 'msg_noespbin'), 'SD') | Out-Null; return }
  if ($cmbSd.SelectedItem -eq $null) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nosd'), 'SD') | Out-Null; return }
  $drive = ([string]$cmbSd.SelectedItem).Substring(0, 2)
  $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_espcopyq' @($script:LastEspBin, $drive)), (T 'title_sd'), 'YesNo', 'Question')
  if ($r -ne 'Yes') { return }
  try {
    New-Item -ItemType Directory -Force -Path (Join-Path "$drive\" 'MAJ') | Out-Null
    Copy-Item $script:LastEspBin (Join-Path "$drive\MAJ" 'firmware.bin') -Force
    $lblStatus.Text = (T 'status_espcopied' $drive); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
  } catch { $lblStatus.Text = (T 'status_copyfail' $_.Exception.Message); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed }
}
function Get-MediaDir {
  $cand = @((Join-Path $script:Root 'carte_sd'), (Join-Path $script:EspDir '..\carte-sd'), (Join-Path $script:EspDir 'carte-sd'), (Join-Path $script:Root 'ESP32\carte-sd'))
  foreach ($d in $cand) {
    try { $f = [IO.Path]::GetFullPath($d); if ((Test-Path $f) -and (Get-ChildItem $f -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 1)) { return $f } } catch {}
  }
  return $null
}
function Get-MediaOnline {
  $ProgressPreference = 'SilentlyContinue'
  [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
  $dest = Join-Path $script:Root 'carte_sd_telechargee'
  try {
    $tree = Invoke-RestMethod -Uri 'https://api.github.com/repos/Boboch49/Smash-Makers/git/trees/main?recursive=1' -Headers @{ 'User-Agent' = 'SmashMakersStudio' } -UseBasicParsing
    $files = @($tree.tree | Where-Object { $_.type -eq 'blob' -and $_.path -like 'ESP32/carte-sd/*' })
    $pre = 'ESP32/carte-sd/'; $n = 0
    if ($files.Count -eq 0) { return $null }
    if (Test-Path $dest) { Remove-Item $dest -Recurse -Force }
    foreach ($f in $files) {
      $rel = $f.path.Substring($pre.Length)
      if ($rel -notlike '*/*' -and $rel -like 'README*') { continue }
      $out = Join-Path $dest ($rel -replace '/', '\')
      New-Item -ItemType Directory -Force -Path (Split-Path $out) | Out-Null
      $url = 'https://raw.githubusercontent.com/Boboch49/Smash-Makers/main/' + ((($f.path -split '/') | ForEach-Object { [uri]::EscapeDataString($_) }) -join '/')
      Invoke-WebRequest -Uri $url -OutFile $out -UseBasicParsing
      $n++; $lblStatus.Text = (T 'status_dl' $n); [System.Windows.Forms.Application]::DoEvents()
    }
    if ($n -gt 0) { return $dest }
  } catch { $txtLog.AppendText("`r`n" + $_.Exception.Message + "`r`n") }
  return $null
}
function Do-PrepSd([bool]$auto) {
  $bin = $script:LastEspBin
  if (-not $bin -or -not (Test-Path $bin)) {
    $bin = Get-ChildItem $script:OutDir -Filter 'ESP32_jeu_SD_*.bin' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName
  }
  if (-not $bin) { [System.Windows.Forms.MessageBox]::Show((T 'msg_noespbin'), 'SD') | Out-Null; return }
  if ($cmbSd.SelectedItem -eq $null) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nosd'), 'SD') | Out-Null; return }
  $drive = ([string]$cmbSd.SelectedItem).Substring(0, 2)
  $di = $null
  try { $di = Get-CimInstance Win32_LogicalDisk -Filter ("DeviceID='{0}'" -f $drive) } catch {}
  if (-not $di -or $di.DriveType -ne 2 -or $drive -ieq $env:SystemDrive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nosd'), 'SD') | Out-Null; return }
  if ([double]$di.Size -gt 70GB) { [System.Windows.Forms.MessageBox]::Show((T 'msg_sdbig' $drive), 'SD') | Out-Null; return }
  if (-not $auto) {
    $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_prepq' @($drive, [math]::Round($di.Size/1GB,1))), (T 'title_sd'), 'YesNo', 'Warning')
    if ($r -ne 'Yes') { return }
  }
  $lblStatus.Text = (T 'status_prepmedia'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkBlue; [System.Windows.Forms.Application]::DoEvents()
  $media = Get-MediaDir
  if (-not $media) { $media = Get-MediaOnline }
  if (-not $media) { $lblStatus.Text = (T 'msg_nomedia'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed; [System.Windows.Forms.MessageBox]::Show((T 'msg_nomedia'), 'SD') | Out-Null; return }
  try {
    if ($di.FileSystem -and $di.FileSystem -notmatch 'FAT') { $txtLog.AppendText("`r`n" + (T 'log_nofat' $di.FileSystem) + "`r`n") }
    $lblStatus.Text = (T 'status_prepwipe' $drive); [System.Windows.Forms.Application]::DoEvents()
    Get-ChildItem -LiteralPath "$drive\" -Force -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne 'System Volume Information' -and $_.Name -ne '$RECYCLE.BIN' } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Recurse -Force -ErrorAction Stop }
    $lblStatus.Text = (T 'status_prepcopy'); [System.Windows.Forms.Application]::DoEvents()
    & robocopy.exe $media "$drive\" /E /XF *.wav /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { throw ('robocopy ' + $LASTEXITCODE) }
    New-Item -ItemType Directory -Force -Path "$drive\MAJ" | Out-Null
    Copy-Item $bin "$drive\MAJ\firmware.bin" -Force -ErrorAction Stop
    $cnt = @(Get-ChildItem -LiteralPath "$drive\" -Recurse -File -Force -ErrorAction SilentlyContinue).Count
    if ((Get-Item "$drive\MAJ\firmware.bin").Length -ne (Get-Item $bin).Length) { throw 'firmware.bin' }
    $txtLog.AppendText("`r`n" + (T 'status_prepdone' @($drive, $cnt)) + "`r`n")
    $lblStatus.Text = (T 'status_prepdone' @($drive, $cnt)); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
  } catch { $lblStatus.Text = (T 'status_prepfail' $_.Exception.Message); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed }
}
New-Btn $form (T 'btn_refresh') 290 747 70 28 { Refresh-Sd } | Out-Null
$btnCopy = New-Btn $form (T 'btn_copysd') 365 747 215 28 { Do-CopySd }
New-Btn $form (T 'btn_outdir') 585 747 105 28 { Start-Process explorer.exe $script:OutDir } | Out-Null
New-Btn $form (T 'btn_serial') 695 747 120 28 {
  if (Resolve-Pio) { Start-Process cmd.exe -ArgumentList '/k', ('""{0}" device monitor -b 115200"' -f $script:Pio) }
} | Out-Null
New-Btn $form (T 'btn_install') 820 747 135 28 { Install-Pio } | Out-Null
Refresh-Sd

# ---------------- installation automatique de PlatformIO ----------------
function Append-LogFile($file, [ref]$pos) {
  try {
    $fs = [System.IO.File]::Open($file, 'Open', 'Read', 'ReadWrite')
    [void]$fs.Seek($pos.Value, 'Begin')
    $sr = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::Default)
    $t = $sr.ReadToEnd(); $pos.Value = $fs.Position; $sr.Close()
    if ($t) { $t = [regex]::Replace($t, '\x1b\[[0-9;]*[A-Za-z]', ''); $txtLog.AppendText($t.Replace("`r`n", "`n").Replace("`n", "`r`n")) }
  } catch {}
}
function Invoke-Logged([string]$exe, [string]$arguments, [string]$wd) {
  $log = Join-Path $env:TEMP 'smash_studio_install.log'; '' | Set-Content $log
  $cmd = '""{0}" {1} > "{2}" 2>&1"' -f $exe, $arguments, $log
  $p = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', $cmd -WorkingDirectory $wd -WindowStyle Hidden -PassThru
  $null = $p.Handle; $pos = 0
  while (-not $p.HasExited) { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 300; Append-LogFile $log ([ref]$pos) }
  Append-LogFile $log ([ref]$pos)
  return $p.ExitCode
}
function Install-Pio {
  $ProgressPreference = 'SilentlyContinue'
  [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
  Set-Busy $true
  $lblStatus.ForeColor = [System.Drawing.Color]::DarkOrange
  try {
    New-Item -ItemType Directory -Force -Path $script:ToolsDir | Out-Null
    $py = Join-Path $script:ToolsDir 'python'
    $pyexe = Join-Path $py 'python.exe'
    $txtLog.Clear()
    if (-not (Test-Path $pyexe)) {
      $lblStatus.Text = (T 'inst_1')
      $txtLog.AppendText((T 'inst_dl') + "`r`n")
      $zip = Join-Path $env:TEMP 'python-embed.zip'
      Invoke-WebRequest -Uri 'https://www.python.org/ftp/python/3.11.9/python-3.11.9-embed-amd64.zip' -OutFile $zip -UseBasicParsing
      New-Item -ItemType Directory -Force -Path $py | Out-Null
      Expand-Archive -Path $zip -DestinationPath $py -Force
      Get-ChildItem $py -Filter 'python*._pth' | ForEach-Object {
        (Get-Content $_.FullName) -replace '^#\s*import site', 'import site' | Set-Content $_.FullName
      }
    }
    $lblStatus.Text = (T 'inst_2')
    $gp = Join-Path $env:TEMP 'get-pip.py'
    Invoke-WebRequest -Uri 'https://bootstrap.pypa.io/get-pip.py' -OutFile $gp -UseBasicParsing
    $rc = Invoke-Logged $pyexe ('"{0}" --no-warn-script-location' -f $gp) $py
    if ($rc -ne 0) { throw (T 'err_pip' $rc) }
    $lblStatus.Text = (T 'inst_3')
    $rc = Invoke-Logged $pyexe '-m pip install --no-warn-script-location platformio' $py
    if ($rc -ne 0) { throw (T 'err_pio' $rc) }
    if (Resolve-Pio) {
      $lblStatus.Text = (T 'inst_ok')
      $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
    } else { throw (T 'err_notfound') }
  } catch {
    $lblStatus.Text = (T 'inst_fail' $_.Exception.Message)
    $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed
    $txtLog.AppendText("`r`n" + (T 'inst_failhint' $_.Exception.Message).Replace("`n","`r`n") + "`r`n")
  }
  Set-Busy $false
}

# ---------------- moteur de compilation ----------------
function Set-Busy([bool]$busy) {
  foreach ($b in $script:Btns) { $b.Enabled = -not $busy }
  if (-not $busy) { Refresh-Gate }
}
function Start-Build($dir, $envName, $outName, $flags, $target) {
  if ($script:Proc -and -not $script:Proc.HasExited) { return }
  if (-not (Resolve-Pio)) {
    $r = [System.Windows.Forms.MessageBox]::Show((T 'ask_install'), 'Smash Makers Studio', 'YesNo', 'Question')
    if ($r -eq 'Yes') { Install-Pio }
    return
  }
  if (-not $dir -or -not (Test-Path $dir)) { [System.Windows.Forms.MessageBox]::Show((T 'err_nodir'), (T 'title_err')) | Out-Null; return }
  Read-UiToCfg
  $flagsNow = if ($flags -eq 'SKR') { Get-SkrFlags } elseif ($flags -eq 'ESP') { Get-EspFlags } else { '' }
  $env:PLATFORMIO_BUILD_FLAGS = $flagsNow
  '' | Set-Content -Path $script:LogFile
  $txtLog.Clear()
  $txtLog.AppendText((T 'log_env' @($envName, $flagsNow)).Replace("`n","`r`n") + "`r`n")
  $script:BuildDir = $dir; $script:BuildEnv = $envName; $script:OutName = $outName; $script:Target = $target
  $tgt = if ($target) { " -t $target" } else { '' }
  $cmd = '""{0}" run -e {1}{2} > "{3}" 2>&1"' -f $script:Pio, $envName, $tgt, $script:LogFile
  $script:LogPos = 0
  $script:Proc = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', $cmd -WorkingDirectory $dir -WindowStyle Hidden -PassThru
  $null = $script:Proc.Handle
  $lblStatus.Text = (T 'status_building' $envName); $lblStatus.ForeColor = [System.Drawing.Color]::DarkOrange
  Set-Busy $true
  $timer.Start()
}
function Read-LogTail {
  try {
    $fs = [System.IO.File]::Open($script:LogFile, 'Open', 'Read', 'ReadWrite')
    [void]$fs.Seek($script:LogPos, 'Begin')
    $sr = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::Default)
    $t = $sr.ReadToEnd(); $script:LogPos = $fs.Position; $sr.Close()
    if ($t) {
      $t = [regex]::Replace($t, '\x1b\[[0-9;]*[A-Za-z]', '')
      $txtLog.AppendText($t.Replace("`r`n", "`n").Replace("`n", "`r`n"))
    }
  } catch {}
}
function Finish-Build {
  Read-LogTail
  $ok = ($script:Proc.ExitCode -eq 0)
  $full = ''
  try { $full = [regex]::Replace((Get-Content $script:LogFile -Raw), '\x1b\[[0-9;]*[A-Za-z]', '') } catch {}
  Show-Errors $full (-not $ok)
  if ($ok -and $script:Target -eq 'upload') {
    $lblStatus.Text = (T 'status_uploaded'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
  } elseif ($ok) {
    $src = Join-Path $script:BuildDir ".pio\build\$($script:BuildEnv)\firmware.bin"
    if (Test-Path $src) {
      $dst = Join-Path $script:OutDir ('{0}_{1}.bin' -f $script:OutName, (Get-Date -Format 'yyyyMMdd_HHmmss'))
      Copy-Item $src $dst -Force
      if ($script:OutName -like 'ESP32*') { $script:LastEspBin = $dst } else { $script:LastBin = $dst }
      $txtLog.AppendText("`r`n" + (T 'log_ok' @($dst, (Get-Item $dst).Length)) + "`r`n")
      $lblStatus.Text = (T $(if ($script:OutName -like 'ESP32*') { 'status_okesp' } else { 'status_ok' }) ([IO.Path]::GetFileName($dst)))
      $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
      if ($script:OutName -like 'ESP32_jeu_SD*' -and $cAutoSd.Checked) { Do-PrepSd $true }
    } else { $lblStatus.Text = (T 'status_nobin'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed }
  } else {
    $txtLog.AppendText("`r`n" + (T 'log_fail' $script:Proc.ExitCode) + "`r`n")
    $lblStatus.Text = (T 'status_fail'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed
  }
  Set-Busy $false
}
$timer = New-Object System.Windows.Forms.Timer
$timer.Interval = 600
$timer.Add_Tick({
  Read-LogTail
  if ($script:Proc.HasExited) { $timer.Stop(); Finish-Build }
})

# ---------------- onglet Tests ----------------
$tT = New-Tab (T 'tab_tests')
$tests = @(
  @((T 'test_0_name'), 'skr_menu_test', 'TEST_menu',      (T 'test_0_desc')),
  @((T 'test_1_name'),        'skr_encoder',   'TEST_encodeurs', (T 'test_1_desc')),
  @((T 'test_2_name'),              'skr_diag',      'TEST_diag',      (T 'test_2_desc')),
  @((T 'test_3_name'),                        'skr_leds',      'TEST_led',       (T 'test_3_desc')),
  @((T 'test_4_name'),               'skr_display',   'TEST_affichage', (T 'test_4_desc')),
  @((T 'test_5_name'),        'skr_test',      'TEST_meca',      (T 'test_5_desc'))
)
$y = 8
foreach ($t in $tests) {
  $h = { $a = $this.Tag; Start-Build $script:SkrDir $a[0] $a[1] 'SKR' '' }
  $tb = New-Btn $tT (T 'btn_compile' $t[0]) 10 $y 290 30 $h
  $tb.Tag = @($t[1], $t[2])
  $l = New-Label $tT $t[3] 310 ($y + 6) 620 20
  if ($t[1] -eq 'skr_test') { $l.ForeColor = [System.Drawing.Color]::DarkRed }
  $y += 38
}
$cOkMenu = New-Chk $tT (T 'chk_okmenu') 10 ($y + 8) 200 $script:Cfg.okMenu
$cOkEnc  = New-Chk $tT (T 'chk_okenc') 220 ($y + 8) 220 $script:Cfg.okEnc
New-Label $tT (T 'lbl_gatehint') 450 ($y + 10) 480 | Out-Null

# ---------------- onglet Jeu final ----------------
$tF = New-Tab (T 'tab_final')
$lblGate = New-Label $tF '' 10 10 900 40
$btnJeu = New-Btn $tF (T 'btn_jeu') 10 58 320 40 { Start-Build $script:SkrDir 'skr_smash' 'JEU_SKR' 'SKR' '' }
New-Label $tF (T 'lbl_jeu') 340 70 600 | Out-Null
function Get-EspEnv { if ($cEspSd.Checked) { 'waveshare_game_sd' } else { 'waveshare_game' } }
function Get-EspName { if ($cEspSd.Checked) { 'ESP32_jeu_SD' } else { 'ESP32_jeu' } }
$btnEsp = New-Btn $tF (T 'btn_esp') 10 108 320 36 { Start-Build $script:EspDir (Get-EspEnv) (Get-EspName) 'ESP' '' }
$btnEspUp = New-Btn $tF (T 'btn_espup') 10 152 320 36 { Start-Build $script:EspDir (Get-EspEnv) (Get-EspName) 'ESP' 'upload' }
New-Label $tF (T 'lbl_espnote') 340 120 600 40 | Out-Null
$cEspSd = New-Chk $tF (T 'chk_espsd') 10 198 900 ([int]$script:Cfg.espSd -eq 1)
$btnEspCopy = New-Btn $tF (T 'btn_espcopy') 10 228 420 34 { Do-CopyEspSd }
New-Label $tF (T 'lbl_espsd') 440 226 480 40 | Out-Null
$lblFirst = New-Object System.Windows.Forms.Label
$lblFirst.Text = (T 'lbl_firstflash'); $lblFirst.Location = New-Object System.Drawing.Point(10, 268); $lblFirst.Size = New-Object System.Drawing.Size(910, 42)
$lblFirst.BackColor = [System.Drawing.Color]::FromArgb(255,140,0); $lblFirst.ForeColor = [System.Drawing.Color]::White
$lblFirst.Font = New-Object System.Drawing.Font('Segoe UI', 10, [System.Drawing.FontStyle]::Bold); $lblFirst.TextAlign = 'MiddleLeft'
$tF.Controls.Add($lblFirst)
function Refresh-EspSd {
  $on = [bool]$cEspSd.Checked
  $lblFirst.Visible = $on
  if ($on) { $btnEspUp.FlatStyle = 'Flat'; $btnEspUp.UseVisualStyleBackColor = $false; $btnEspUp.BackColor = [System.Drawing.Color]::FromArgb(255,140,0); $btnEspUp.ForeColor = [System.Drawing.Color]::White; $btnEspUp.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
  else { $btnEspUp.FlatStyle = 'Standard'; $btnEspUp.UseVisualStyleBackColor = $true; $btnEspUp.BackColor = [System.Drawing.SystemColors]::Control; $btnEspUp.ForeColor = [System.Drawing.SystemColors]::ControlText; $btnEspUp.Font = $form.Font }
}
$cEspSd.Add_CheckedChanged({ Refresh-EspSd })
Refresh-EspSd
$cAutoSd = New-Chk $tF (T 'chk_autosd') 10 318 910 ([int]$script:Cfg.autoSd -eq 1)
$btnPrepSd = New-Btn $tF (T 'btn_prepsd') 10 348 420 34 { Do-PrepSd $false }
New-Label $tF (T 'lbl_prepsd') 440 346 480 40 | Out-Null
$cAutoSd.Add_CheckedChanged({
  if ($cAutoSd.Checked -and -not $script:Loading) {
    $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_autosd_warn'), (T 'title_sd'), 'YesNo', 'Warning')
    if ($r -ne 'Yes') { $cAutoSd.Checked = $false; return }
  }
  Read-UiToCfg; Save-Cfg
})
function Refresh-Gate {
  $okAll = ($cOkMenu.Checked -and $cOkEnc.Checked)
  $btnJeu.Enabled = $okAll
  if ($okAll) { $lblGate.Text = (T 'gate_ok'); $lblGate.ForeColor = [System.Drawing.Color]::DarkGreen }
  else { $lblGate.Text = (T 'gate_no'); $lblGate.ForeColor = [System.Drawing.Color]::DarkRed }
}
$chg = { $script:Cfg.okMenu = [bool]$cOkMenu.Checked; $script:Cfg.okEnc = [bool]$cOkEnc.Checked; Save-Cfg; Refresh-Gate }
$cOkMenu.Add_CheckedChanged($chg); $cOkEnc.Add_CheckedChanged($chg)

# bouton enregistrer dans l'onglet reglages
New-Btn $tR (T 'btn_save') 700 6 200 26 { Read-UiToCfg; $lblStatus.Text = (T 'status_saved'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen } | Out-Null
New-Btn $tS (T 'btn_save2') 10 130 160 28 { Read-UiToCfg; $lblStatus.Text = (T 'status_saved'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen } | Out-Null

Refresh-Gate
$form.Add_Shown({
  $form.Activate()
  if (-not (Resolve-Pio)) {
    $r = [System.Windows.Forms.MessageBox]::Show((T 'ask_first'), 'Smash Makers Studio', 'YesNo', 'Question')
    if ($r -eq 'Yes') { Install-Pio }
  }
})
$form.Add_FormClosing({ Read-UiToCfg })
foreach ($c in @($form.Controls)) { if ($c.Location.Y -ge 740) { $c.Anchor = 'Bottom,Left' } }
[void]$form.ShowDialog()
if ($script:Restart) {
  Start-Process -FilePath 'powershell.exe' -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-STA','-WindowStyle','Hidden','-File',('"{0}"' -f $PSCommandPath)
}
