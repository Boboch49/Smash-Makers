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
  ballYSteps = 40000; ballZSteps = 40000; paddleSteps = 40000; ballAccelMs2 = 5
  matchTarget = 11; setsToWin = 2
  travelXmm = 550.0; travelYmm = 663.7375; travelZmm = 572.79; travelE0mm = 550.0
  serveMarginMm = 10
  edgeMarginMm = 0
  zOffsetJ1mm = 0; zOffsetJ2mm = 0
  gameCurrentZma = 2000
  gameCurrentXma = 1200; gameCurrentYma = 1200; gameCurrentE0ma = 1200
  forceZSpreadCycle = 0
  sgPctX = 78; sgPctY = 84; sgPctZ = 78; sgPctE0 = 78
  audioMaster = 65; audioCodec = 85
  okMenu = $false; okEnc = $false
  lang = ''
  topMost = 1
  espSd = 1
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
  $tz = [int][math]::Round([double]$c.travelZmm * 80)
  $te0 = [int][math]::Round([double]$c.travelE0mm * 80)
  "-DMENU_ENC_STEPS=$($c.menuSteps) -DMENU_ENC_INVERT=$($c.menuInvert) -DENCODER_SENSITIVITY_J1=$($c.sensJ1) -DENCODER_SENSITIVITY_J2=$($c.sensJ2) " +
  "-DENCODER_REVERSE_J1=$($c.revJ1) -DENCODER_REVERSE_J2=$($c.revJ2) -DGAME_SPEED=$($c.speed) -DGAME_ACCEL=$($c.accel) " +
  "-DMATCH_TARGET=$($c.matchTarget) -DMATCH_SETS_TO_WIN=$($c.setsToWin) -DTRAVEL_X_STEPS=$tx -DTRAVEL_Y_STEPS=$ty -DTRAVEL_Z_STEPS=$tz -DTRAVEL_E0_STEPS=$te0 " +
  "-DREBOUND_INSET_MM=$([int][math]::Round([double]$c.serveMarginMm)) " +
  "-DEDGE_INSET_MM=$([int][math]::Round([double]$c.edgeMarginMm)) " +
  "-DPADDLE_Z_OFFSET_J1_TENTHS=$([int][math]::Round([double]$c.zOffsetJ1mm * 10)) -DPADDLE_Z_OFFSET_J2_TENTHS=$([int][math]::Round([double]$c.zOffsetJ2mm * 10)) " +
  "-DGAME_CURRENT_Z_MA=$([int]$c.gameCurrentZma) " +
  "-DGAME_CURRENT_X_MA=$([int]$c.gameCurrentXma) -DGAME_CURRENT_Y_MA=$([int]$c.gameCurrentYma) -DGAME_CURRENT_E0_MA=$([int]$c.gameCurrentE0ma) " +
  "-DFORCE_Z_SPREADCYCLE=$([int]$c.forceZSpreadCycle) " +
  "-DSG_CONTACT_PCT_X=$([int]$c.sgPctX) -DSG_CONTACT_PCT_Y=$([int]$c.sgPctY) -DSG_CONTACT_PCT_Z=$([int]$c.sgPctZ) -DSG_CONTACT_PCT_E0=$([int]$c.sgPctE0) " +
  "-DBALL_Y_MAX_STEPS=$([int]$c.ballYSteps) -DBALL_Z_MAX_STEPS=$([int]$c.ballZSteps) -DPADDLE_SPEED_STEPS=$([int]$c.paddleSteps) " +
  "-DBALL_ACCEL=$([int][math]::Round([double]$c.ballAccelMs2 * 80000)) " +
  "-DBALL_SPEED_STEPS=$(([math]::Sqrt([double]$c.ballYSteps * [double]$c.ballYSteps + [double]$c.ballZSteps * [double]$c.ballZSteps)).ToString('0.00', $inv))f"
}
function Get-EspFlags { "-DAUDIO_MASTER_VOLUME=$($script:Cfg.audioMaster) -DAUDIO_CODEC_VOLUME=$($script:Cfg.audioCodec)" }

# ---------------- fenetre ----------------
$form = New-Object System.Windows.Forms.Form
$form.Text = 'Smash Makers Studio - Arcade Makers - 04/12/2026'
$form.Size = New-Object System.Drawing.Size(1090, 824)
$form.MinimumSize = New-Object System.Drawing.Size(900, 650)
$form.StartPosition = 'CenterScreen'
$form.Font = New-Object System.Drawing.Font('Segoe UI', 9)


# ---------------- en-tete : logo Arcade Makers + date de creation ----------------
$script:CreationDate = '04/12/2026'
$hdr = New-Object System.Windows.Forms.Panel
$hdr.Location = '0,0'; $hdr.Size = '980,68'; $hdr.BackColor = [System.Drawing.Color]::FromArgb(20,24,38)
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
$hdr.Controls.Add($lblLang)
$cmbLang = New-Object System.Windows.Forms.ComboBox; $cmbLang.DropDownStyle = 'DropDownList'
$cmbLang.Location = '770,20'; $cmbLang.Size = '170,24'
foreach ($k in $script:LangList.Keys) { [void]$cmbLang.Items.Add([string]$script:LangList[$k]) }
$cmbLang.SelectedIndex = [array]::IndexOf(@($script:LangList.Keys), $script:LangCode)
$cmbLang.Add_SelectedIndexChanged({
  $code = @($script:LangList.Keys)[$cmbLang.SelectedIndex]
  if ($code -and $code -ne $script:LangCode) { $script:Cfg.lang = $code; Save-Cfg; $script:Restart = $true; $form.Close() }
})
$hdr.Controls.Add($cmbLang)
$chkTop = New-Object System.Windows.Forms.CheckBox
$chkTop.Text = (T 'chk_top'); $chkTop.Location = '770,45'; $chkTop.Size = '195,20'; $chkTop.ForeColor = [System.Drawing.Color]::White
$chkTop.Checked = ([int]$script:Cfg.topMost -eq 1)
$form.TopMost = $chkTop.Checked
$chkTop.Add_CheckedChanged({ $form.TopMost = $chkTop.Checked; $script:Cfg.topMost = [int]$chkTop.Checked; Save-Cfg })
$hdr.Controls.Add($chkTop)

$tabs = New-Object System.Windows.Forms.TabControl
$tabs.Location = '10,74'; $tabs.Size = '945,340'
$tabs.Anchor = 'Top,Left,Right,Bottom'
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
$nSensJ1 = New-Num $tR 345 30 1 500 0 $script:Cfg.sensJ1
New-Label $tR (T 'lbl_sensJ2') 450 32 160 | Out-Null
$nSensJ2 = New-Num $tR 615 30 1 500 0 $script:Cfg.sensJ2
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
New-Label $tR (T 'lbl_tz') 10 244 330 | Out-Null
$nTz = New-Num $tR 345 242 100 1000 2 $script:Cfg.travelZmm
New-Label $tR (T 'lbl_te0') 450 244 200 | Out-Null
$nTe0 = New-Num $tR 655 242 100 1000 2 $script:Cfg.travelE0mm
$lw = New-Label $tR (T 'lbl_warn') 10 270 900
$lw.ForeColor = [System.Drawing.Color]::DarkRed

New-Label $tR (T 'sec_safety') 10 300 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_servemargin') 10 324 330 | Out-Null
$nServeMargin = New-Num $tR 345 322 0 50 1 $script:Cfg.serveMarginMm
# Reglage fin de l'alignement balle / raquette sur Z (mm, + = balle vers le Z max), au service et a la frappe.
New-Label $tR (T 'lbl_zoffsetj1') 450 324 200 | Out-Null
$nZOffJ1 = New-Num $tR 655 322 -50 50 1 $script:Cfg.zOffsetJ1mm
New-Label $tR (T 'lbl_servemarginwarn') 10 350 900 | Out-Null

New-Label $tR (T 'lbl_edgemargin') 10 378 330 | Out-Null
# Doit rester sous la ligne de rebond (10 mm) : a 10 mm ou plus, un point marque coupait la carte.
$nEdgeMargin = New-Num $tR 345 376 0 9 1 $script:Cfg.edgeMarginMm
New-Label $tR (T 'lbl_zoffsetj2') 450 378 200 | Out-Null
$nZOffJ2 = New-Num $tR 655 376 -50 50 1 $script:Cfg.zOffsetJ2mm
New-Label $tR (T 'lbl_edgemarginwarn') 10 404 900 | Out-Null
$lew = New-Label $tR (T 'lbl_edgemarginwarn2') 10 424 900
$lew.ForeColor = [System.Drawing.Color]::DarkRed

New-Label $tR (T 'sec_zcurrent') 10 458 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_zcurrent') 10 482 330 | Out-Null
$nZCurrent = New-Num $tR 345 480 600 2000 0 $script:Cfg.gameCurrentZma
New-Label $tR (T 'lbl_zcurrentwarn') 10 508 900 | Out-Null
New-Label $tR (T 'lbl_xcurrent') 10 540 330 | Out-Null
$nXCurrent = New-Num $tR 345 538 200 2000 0 $script:Cfg.gameCurrentXma
New-Label $tR (T 'lbl_e0current') 450 540 200 | Out-Null
$nE0Current = New-Num $tR 655 538 200 2000 0 $script:Cfg.gameCurrentE0ma
New-Label $tR (T 'lbl_ycurrent') 10 566 330 | Out-Null
$nYCurrent = New-Num $tR 345 564 200 2000 0 $script:Cfg.gameCurrentYma
$cForceSpreadCycle = New-Chk $tR (T 'chk_forcespreadcycle') 10 592 900 ($script:Cfg.forceZSpreadCycle -eq 1)
$cForceSpreadCycle.ForeColor = [System.Drawing.Color]::DarkRed
New-Label $tR (T 'lbl_forcespreadcyclewarn') 10 616 900 | Out-Null

New-Label $tR (T 'sec_match') 10 650 300 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_points') 10 674 330 | Out-Null
$nTarget = New-Num $tR 345 672 3 30 0 $script:Cfg.matchTarget
New-Label $tR (T 'lbl_sets') 450 674 200 | Out-Null
$nSets = New-Num $tR 655 672 1 5 0 $script:Cfg.setsToWin

New-Label $tR (T 'sec_gamespeeds') 10 706 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_ballysteps') 10 730 330 | Out-Null
$nBallY = New-Num $tR 345 728 1000 46000 0 $script:Cfg.ballYSteps
New-Label $tR (T 'lbl_ballzsteps') 450 730 200 | Out-Null
# Z en 1/8 + SpreadCycle permanent en jeu : jusqu'a 46000 pas/s (monter par paliers : demi-tours secs a chaque rebond).
$nBallZ = New-Num $tR 655 728 1000 46000 0 $script:Cfg.ballZSteps
New-Label $tR (T 'lbl_paddlesteps') 10 762 330 | Out-Null
# Raquettes et balle en 1/8 + SpreadCycle en jeu (firmware) : jusqu'a 46000 pas/s comptes en 1/16 (57,5 cm/s), limite du moteur de pas a 48 kHz.
$nPaddleSteps = New-Num $tR 345 760 1000 46000 0 $script:Cfg.paddleSteps
# Acceleration de la balle (Y et Z) : rebonds arrondis, valide au banc a 5 m/s2 (onglet Test rebonds).
New-Label $tR (T 'lbl_ballaccel') 450 762 200 | Out-Null
$nBallAccel = New-Num $tR 655 760 0.25 10 2 $script:Cfg.ballAccelMs2
New-Label $tR (T 'lbl_gamespeedsnote') 10 792 900 36 | Out-Null

# Seuil de contact StallGuard par axe (prises d'origine et tests de vitesse).
New-Label $tR (T 'sec_sgcontact') 10 836 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_sgpctx') 10 862 330 | Out-Null
$nSgPctX = New-Num $tR 345 860 60 92 0 $script:Cfg.sgPctX
New-Label $tR (T 'lbl_sgpcte0') 450 862 200 | Out-Null
$nSgPctE0 = New-Num $tR 655 860 60 92 0 $script:Cfg.sgPctE0
New-Label $tR (T 'lbl_sgpcty') 10 888 330 | Out-Null
$nSgPctY = New-Num $tR 345 886 60 92 0 $script:Cfg.sgPctY
New-Label $tR (T 'lbl_sgpctz') 450 888 200 | Out-Null
$nSgPctZ = New-Num $tR 655 886 60 92 0 $script:Cfg.sgPctZ
New-Label $tR (T 'lbl_sgpctnote') 10 916 900 52 | Out-Null
# Le contenu de cet onglet depasse la hauteur visible de la zone d'onglets : forcer la barre de
# defilement verticale (AutoScroll seul ne la fait pas toujours apparaitre de façon fiable).
$tR.AutoScrollMinSize = New-Object System.Drawing.Size(0, 980)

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
  $c.ballYSteps = [int]$nBallY.Value; $c.ballZSteps = [int]$nBallZ.Value; $c.paddleSteps = [int]$nPaddleSteps.Value; $c.ballAccelMs2 = [double]$nBallAccel.Value
  $c.travelXmm = [double]$nTx.Value; $c.travelYmm = [double]$nTy.Value
  $c.travelZmm = [double]$nTz.Value; $c.travelE0mm = [double]$nTe0.Value
  $c.serveMarginMm = [double]$nServeMargin.Value
  $c.edgeMarginMm = [double]$nEdgeMargin.Value
  $c.zOffsetJ1mm = [double]$nZOffJ1.Value; $c.zOffsetJ2mm = [double]$nZOffJ2.Value
  $c.gameCurrentZma = [int]$nZCurrent.Value
  $c.gameCurrentXma = [int]$nXCurrent.Value; $c.gameCurrentYma = [int]$nYCurrent.Value; $c.gameCurrentE0ma = [int]$nE0Current.Value
  $c.forceZSpreadCycle = [int]$cForceSpreadCycle.Checked
  $c.sgPctX = [int]$nSgPctX.Value; $c.sgPctY = [int]$nSgPctY.Value; $c.sgPctZ = [int]$nSgPctZ.Value; $c.sgPctE0 = [int]$nSgPctE0.Value
  $c.matchTarget = [int]$nTarget.Value; $c.setsToWin = [int]$nSets.Value
  $c.audioMaster = [int]$nAudM.Value; $c.audioCodec = [int]$nAudC.Value
  if ($cEspSd) { $c.espSd = [int]$cEspSd.Checked }
  Save-Cfg
}

# ---------------- zone de log + barre du bas ----------------
$txtLog = New-Object System.Windows.Forms.TextBox
$txtLog.Multiline = $true; $txtLog.ReadOnly = $true; $txtLog.ScrollBars = 'Vertical'
$txtLog.Font = New-Object System.Drawing.Font('Consolas', 9)
$txtLog.BackColor = [System.Drawing.Color]::Black; $txtLog.ForeColor = [System.Drawing.Color]::LightGray
$txtLog.Location = '10,551'; $txtLog.Size = '945,160'
$txtLog.Anchor = 'Bottom,Left,Right'
$form.Controls.Add($txtLog)

$lblStatus = New-Object System.Windows.Forms.Label
$lblStatus.Location = '10,416'; $lblStatus.Size = '945,24'; $lblStatus.Font = New-Object System.Drawing.Font('Segoe UI', 10, [System.Drawing.FontStyle]::Bold)
$lblStatus.Anchor = 'Bottom,Left,Right'
$lblStatus.Text = (T 'status_ready'); $form.Controls.Add($lblStatus)

$lblErr = New-Object System.Windows.Forms.Label
$lblErr.Location = '10,444'; $lblErr.Size = '640,18'
$lblErr.Text = (T 'lbl_err')
$lblErr.Anchor = 'Bottom,Left'
$form.Controls.Add($lblErr)
$lstErr = New-Object System.Windows.Forms.ListBox
$lstErr.Location = '10,464'; $lstErr.Size = '945,82'; $lstErr.HorizontalScrollbar = $true
$lstErr.Font = New-Object System.Drawing.Font('Consolas', 9)
$lstErr.Anchor = 'Bottom,Left,Right'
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
$btnRep.Text = (T 'btn_report'); $btnRep.Location = '735,441'; $btnRep.Size = '220,22'
$btnRep.Add_Click({
  $t = ($lstErr.Items | ForEach-Object { $_ }) -join "`r`n"
  [System.Windows.Forms.Clipboard]::SetText((T 'rep_env' $script:BuildEnv) + "`r`n" + $t + "`r`n`r`n" + (T 'rep_log') + "`r`n" + $txtLog.Text)
  $lblStatus.Text = (T 'status_report'); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
})
$btnRep.Anchor = 'Bottom,Right'
$form.Controls.Add($btnRep)

$lblSd = New-Label $form (T 'lbl_sd') 10 662 70
$lblSd.Anchor = 'Bottom,Left'
$cmbSd = New-Object System.Windows.Forms.ComboBox; $cmbSd.DropDownStyle = 'DropDownList'
$cmbSd.Location = '80,659'; $cmbSd.Size = '200,24'; $cmbSd.Anchor = 'Bottom,Left'; $form.Controls.Add($cmbSd)
function Refresh-Sd {
  $prevDrive = if ($cmbSd.SelectedItem) { ([string]$cmbSd.SelectedItem).Substring(0, 2) } else { $null }
  $cmbSd.Items.Clear()
  try {
    Get-CimInstance Win32_LogicalDisk | Where-Object { $_.DriveType -eq 2 } | ForEach-Object {
      [void]$cmbSd.Items.Add(('{0} {1}' -f $_.DeviceID, $_.VolumeName))
    }
  } catch {}
  # Garde la cle choisie par l'utilisateur si elle est toujours branchee, au lieu de revenir toujours au premier lecteur trouve.
  if ($prevDrive) {
    for ($i = 0; $i -lt $cmbSd.Items.Count; $i++) {
      if (([string]$cmbSd.Items[$i]).StartsWith($prevDrive)) { $cmbSd.SelectedIndex = $i; return }
    }
  }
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
$btnSdRefresh = New-Btn $form (T 'btn_refresh') 290 657 70 28 { Refresh-Sd }
$btnCopy = New-Btn $form (T 'btn_copysd') 365 657 215 28 { Do-CopySd }
$btnSdOutdir = New-Btn $form (T 'btn_outdir') 585 657 105 28 { Start-Process explorer.exe $script:OutDir }
$btnSdSerial = New-Btn $form (T 'btn_serial') 695 657 120 28 {
  if (Resolve-Pio) { Start-Process cmd.exe -ArgumentList '/k', ('""{0}" device monitor -b 115200"' -f $script:Pio) }
}
$btnSdInstall = New-Btn $form (T 'btn_install') 820 657 135 28 { Install-Pio }
$btnSdEject = New-Btn $form (T 'btn_eject') 965 657 110 28 { Eject-Sd }
foreach ($bSd in @($btnSdRefresh,$btnCopy,$btnSdOutdir,$btnSdSerial,$btnSdInstall,$btnSdEject)) { $bSd.Anchor = 'Bottom,Left' }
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
function Eject-Sd {
  if (-not $cmbSd.SelectedItem) { [System.Windows.Forms.MessageBox]::Show((T 'msg_nosd'), 'SD') | Out-Null; return }
  $drive = ([string]$cmbSd.SelectedItem).Substring(0, 2)
  try {
    $shellCom = New-Object -ComObject Shell.Application
    $ns = $shellCom.NameSpace(17)
    $item = $ns.ParseName("$drive\")
    if ($item) {
      $item.InvokeVerb('Eject')
      $lblStatus.Text = (T 'status_ejected' $drive); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
      Refresh-Sd
    } else {
      $lblStatus.Text = (T 'status_ejectfail' (T 'msg_nosd')); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed
    }
  } catch {
    $lblStatus.Text = (T 'status_ejectfail' $_.Exception.Message); $lblStatus.ForeColor = [System.Drawing.Color]::DarkRed
  }
}
function Try-AutoCopySd([string]$binPath, [bool]$isEsp) {
  Refresh-Sd
  # Utilise la cle choisie dans le menu deroulant (affectee par l'utilisateur), pas uniquement la detection automatique.
  if (-not $cmbSd.SelectedItem) { $txtLog.AppendText("`r`n" + (T 'log_nosd_auto') + "`r`n"); return }
  $drive = ([string]$cmbSd.SelectedItem).Substring(0, 2)
  try {
    if ($isEsp) {
      New-Item -ItemType Directory -Force -Path (Join-Path "$drive\" 'MAJ') | Out-Null
      Copy-Item $binPath (Join-Path "$drive\MAJ" 'firmware.bin') -Force
    } else {
      Copy-Item $binPath (Join-Path "$drive\" 'firmware.bin') -Force
    }
    $txtLog.AppendText("`r`n" + (T 'log_autocopied' $drive) + "`r`n")
    $lblStatus.Text = (T 'status_autocopied' $drive); $lblStatus.ForeColor = [System.Drawing.Color]::DarkGreen
  } catch {
    $txtLog.AppendText("`r`n" + (T 'log_autocopyfail' $_.Exception.Message) + "`r`n")
  }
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
      Try-AutoCopySd $dst ($script:OutName -like 'ESP32*')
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

# ---------------- mesure reelle des axes (liaison serie avec la carte deja flashee) ----------------
New-Label $tT (T 'sec_measure') 10 300 500 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tT (T 'lbl_measureport') 10 328 100 | Out-Null
$cmbPort = New-Object System.Windows.Forms.ComboBox
$cmbPort.Location = New-Object System.Drawing.Point(115, 325); $cmbPort.Size = New-Object System.Drawing.Size(140, 22)
$cmbPort.DropDownStyle = 'DropDownList'
$tT.Controls.Add($cmbPort)
function Refresh-PortCombo($combo) {
  if (-not $combo) { return }
  $cur = $combo.SelectedItem
  $combo.Items.Clear()
  foreach ($p in ([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object)) { [void]$combo.Items.Add($p) }
  if ($cur -and $combo.Items.Contains($cur)) { $combo.SelectedItem = $cur }
  elseif ($combo.Items.Count -gt 0) { $combo.SelectedIndex = 0 }
}
function Refresh-SkrPorts { Refresh-PortCombo $cmbPort; Refresh-PortCombo $script:cmbPortD; Refresh-PortCombo $script:cmbPortC; Refresh-PortCombo $script:cmbPortV; Refresh-PortCombo $script:cmbPortM; if ($script:cmbPortB) { Refresh-PortCombo $script:cmbPortB } }
New-Btn $tT (T 'btn_refreshport') 265 324 150 24 { Refresh-SkrPorts } | Out-Null
Refresh-SkrPorts
function Close-SkrPort { if ($script:SkrPort) { try { if ($script:SkrPort.IsOpen) { $script:SkrPort.Close() } } catch {}; $script:SkrPort = $null } }
function Open-SkrPort([string]$portNameOverride = $null) {
  $portName = if ($portNameOverride) { $portNameOverride } elseif ($cmbPort.SelectedItem) { [string]$cmbPort.SelectedItem } else { $null }
  if (-not $portName) { [System.Windows.Forms.MessageBox]::Show((T 'msg_noport'), 'Smash Makers Studio') | Out-Null; return $null }
  if ($script:SkrPort -and $script:SkrPort.IsOpen -and $script:SkrPort.PortName -eq $portName) { return $script:SkrPort }
  Close-SkrPort
  try {
    $sp = New-Object -TypeName System.IO.Ports.SerialPort -ArgumentList $portName, 115200
    $sp.NewLine = "`n"; $sp.ReadTimeout = 1000; $sp.DtrEnable = $true
    $sp.Open(); Start-Sleep -Milliseconds 1800; $sp.DiscardInBuffer()
  } catch {
    [System.Windows.Forms.MessageBox]::Show((T 'msg_portfail' $_.Exception.Message), 'Smash Makers Studio') | Out-Null
    return $null
  }
  $script:SkrPort = $sp
  return $sp
}
function Measure-Axis([string]$axisCode, $resultLbl) {
  if ($script:CalActive) { Stop-EncCal }
  $wasDebugOn = [bool]$script:DebugActive
  if ($wasDebugOn -and $script:DebugTimer) { try { $script:DebugTimer.Stop() } catch {} }
  try {
  Measure-AxisCore $axisCode $resultLbl
  } finally {
    if ($wasDebugOn -and $script:SkrPort -and $script:SkrPort.IsOpen -and $script:DebugTimer) {
      try { $script:SkrPort.DiscardInBuffer() } catch {}
      try { $script:DebugTimer.Start() } catch {}
    }
  }
}
function Measure-AxisCore([string]$axisCode, $resultLbl) {
  $sp = Open-SkrPort
  if (-not $sp) { return }
  Set-Busy $true
  $resultLbl.Text = (T 'measure_running')
  $resultLbl.ForeColor = [System.Drawing.Color]::DarkOrange
  $txtLog.Clear()
  $txtLog.AppendText((T 'log_measure_pause') + "`r`n")
  try { $sp.DiscardInBuffer(); $sp.WriteLine("PAUSE") } catch {}
  $pauseDeadline = (Get-Date).AddSeconds(3)
  while ((Get-Date) -lt $pauseDeadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $pl = $null
    try { $pl = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($pl)) { continue }
    $txtLog.AppendText($pl.TrimEnd("`r") + "`r`n")
  }
  $txtLog.AppendText((T 'log_measure_start' $axisCode) + "`r`n")
  try { $sp.WriteLine("MEASURE $axisCode") } catch {
    $txtLog.AppendText((T 'log_measure_sendfail') + "`r`n"); $resultLbl.Text = (T 'measure_fail'); $resultLbl.ForeColor = [System.Drawing.Color]::DarkRed
    Set-Busy $false; return
  }
  $deadline = (Get-Date).AddSeconds(130)
  $final = $null
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r")
    $txtLog.AppendText($line + "`r`n")
    if ($line -like 'MESURE RESULTAT*') { $final = $line; break }
    if ($line -like 'MESURE ECHEC*' -or $line -like 'ARRET*' -or $line -like '*REFUSE*') { break }
  }
  Set-Busy $false
  if ($final -and ($final -match 'MM=([0-9\.,]+)')) {
    $mm = [double]::Parse(($Matches[1] -replace ',', '.'), $inv)
    $resultLbl.Text = (T 'measure_result' (Fmt $mm))
    $resultLbl.ForeColor = [System.Drawing.Color]::DarkGreen
    $txtLog.AppendText("`r`n" + (T 'log_measure_done' @($axisCode, (Fmt $mm))) + "`r`n")
  } else {
    $resultLbl.Text = (T 'measure_fail')
    $resultLbl.ForeColor = [System.Drawing.Color]::DarkRed
    $txtLog.AppendText("`r`n" + (T 'log_measure_timeout') + "`r`n")
  }
}
$axisRow = @(@('X', 10), @('Y', 230), @('Z', 450), @('E0', 670))
$measureHandler = { $a = $this.Tag; Measure-Axis $a[0] $a[1] }
foreach ($ax in $axisRow) {
  $lblResult = New-Label $tT (T 'measure_idle') $ax[1] 396 200 20
  $btn = New-Btn $tT (T 'btn_measure' $ax[0]) $ax[1] 363 200 30 $measureHandler
  $btn.Tag = @($ax[0], $lblResult)
}
New-Label $tT (T 'lbl_measurewarn') 10 430 900 50 | Out-Null

# ---------------- onglet Mode debug (carte connectee pendant le jeu, erreurs en direct) ----------------
$tD = New-Tab (T 'tab_debug')
New-Label $tD (T 'sec_debug') 10 10 500 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tD (T 'lbl_debugwarn') 10 32 920 32 | Out-Null
New-Label $tD (T 'lbl_measureport') 10 70 100 | Out-Null
$script:cmbPortD = New-Object System.Windows.Forms.ComboBox
$script:cmbPortD.Location = New-Object System.Drawing.Point(115, 67); $script:cmbPortD.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortD.DropDownStyle = 'DropDownList'
$tD.Controls.Add($script:cmbPortD)
New-Btn $tD (T 'btn_refreshport') 265 66 150 24 { Refresh-SkrPorts } | Out-Null
$script:DebugActive = $false
$script:DebugRxBuf = ''
$script:DebugFaultCount = 0
$lblDebugStatus = New-Label $tD (T 'status_debugoff') 440 70 260
$lblDebugStatus.ForeColor = [System.Drawing.Color]::Gray
$lblDebugFaults = New-Label $tD (T 'lbl_debugfaults' 0) 700 70 230
$rtfDebug = New-Object System.Windows.Forms.RichTextBox
$rtfDebug.Location = New-Object System.Drawing.Point(10, 204); $rtfDebug.Size = New-Object System.Drawing.Size(920, 170)
$rtfDebug.Anchor = 'Top,Left,Right,Bottom'
$rtfDebug.ReadOnly = $true; $rtfDebug.Font = New-Object System.Drawing.Font('Consolas', 9)
$rtfDebug.BackColor = [System.Drawing.Color]::Black; $rtfDebug.ForeColor = [System.Drawing.Color]::LightGray
$tD.Controls.Add($rtfDebug)
function Append-DebugLine([string]$line) {
  if ([string]::IsNullOrWhiteSpace($line)) { return }
  $ts = (Get-Date).ToString('HH:mm:ss.fff')
  $isFault = ($line -match '^(ARRET|DEFAUT|MESURE ECHEC|HOME ECHEC|UARTTEST ECHEC)' -or $line -match 'REFUSE')
  $start = $rtfDebug.TextLength
  $rtfDebug.AppendText("[$ts] $line`r`n")
  $end = $rtfDebug.TextLength
  $rtfDebug.Select($start, $end - $start)
  $style = if ($isFault) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
  $rtfDebug.SelectionColor = if ($isFault) { [System.Drawing.Color]::Red } else { [System.Drawing.Color]::LightGray }
  $rtfDebug.SelectionFont = New-Object System.Drawing.Font('Consolas', 9, $style)
  $rtfDebug.Select($end, 0)
  $rtfDebug.ScrollToCaret()
  if ($isFault) {
    $script:DebugFaultCount++
    $lblDebugFaults.Text = (T 'lbl_debugfaults' $script:DebugFaultCount)
    $lblDebugFaults.ForeColor = [System.Drawing.Color]::DarkRed
  }
}
$script:DebugTimer = New-Object System.Windows.Forms.Timer
$script:DebugTimer.Interval = 150
$script:DebugTimer.Add_Tick({
  if (-not $script:SkrPort -or -not $script:SkrPort.IsOpen) { return }
  $chunk = $null
  try { $chunk = $script:SkrPort.ReadExisting() } catch { return }
  if (-not $chunk) { return }
  $script:DebugRxBuf += $chunk
  while ($script:DebugRxBuf.IndexOf("`n") -ge 0) {
    $idx = $script:DebugRxBuf.IndexOf("`n")
    $line = $script:DebugRxBuf.Substring(0, $idx).TrimEnd("`r")
    $script:DebugRxBuf = $script:DebugRxBuf.Substring($idx + 1)
    Append-DebugLine $line
  }
})
$btnDebugConn = New-Btn $tD (T 'btn_debugconn') 10 100 220 30 {
  if ($script:DebugActive) {
    $script:DebugTimer.Stop()
    $script:DebugActive = $false
    Close-SkrPort
    $btnDebugConn.Text = (T 'btn_debugconn')
    $lblDebugStatus.Text = (T 'status_debugoff'); $lblDebugStatus.ForeColor = [System.Drawing.Color]::Gray
  } else {
    if ($script:CalActive) { Stop-EncCal }
    $portOverride = if ($script:cmbPortD.SelectedItem) { [string]$script:cmbPortD.SelectedItem } else { $null }
    $sp2 = Open-SkrPort $portOverride
    if (-not $sp2) { return }
    $script:DebugRxBuf = ''
    $script:DebugActive = $true
    $script:DebugTimer.Start()
    $btnDebugConn.Text = (T 'btn_debugdisc')
    $lblDebugStatus.Text = (T 'status_debugon'); $lblDebugStatus.ForeColor = [System.Drawing.Color]::DarkGreen
    Append-DebugLine (T 'log_debugstart')
  }
}
New-Btn $tD (T 'btn_debugclear') 240 100 150 30 { $rtfDebug.Clear(); $script:DebugFaultCount = 0; $lblDebugFaults.Text = (T 'lbl_debugfaults' 0); $lblDebugFaults.ForeColor = [System.Drawing.Color]::Gray } | Out-Null
New-Label $tD (T 'lbl_debugsend') 10 140 330 | Out-Null
$txtDebugCmd = New-Object System.Windows.Forms.TextBox
$txtDebugCmd.Location = New-Object System.Drawing.Point(345, 138); $txtDebugCmd.Size = New-Object System.Drawing.Size(220, 22)
$txtDebugCmd.Anchor = 'Top,Left,Right'
$tD.Controls.Add($txtDebugCmd)
$sendDebugCmd = {
  if (-not $script:DebugActive -or -not $script:SkrPort -or -not $script:SkrPort.IsOpen) {
    [System.Windows.Forms.MessageBox]::Show((T 'msg_debugnotconnected'), 'Smash Makers Studio') | Out-Null; return
  }
  $cmd = $txtDebugCmd.Text.Trim()
  if (-not $cmd) { return }
  try { $script:SkrPort.WriteLine($cmd); Append-DebugLine ('> ' + $cmd) } catch {}
  $txtDebugCmd.Clear()
}
$btnDebugSend = New-Btn $tD (T 'btn_debugsend') 575 136 120 26 $sendDebugCmd
$btnDebugSend.Anchor = 'Top,Right'
$txtDebugCmd.Add_KeyDown({ if ($_.KeyCode -eq 'Enter') { & $sendDebugCmd; $_.SuppressKeyPress = $true } })
$lblDebugSendHint = New-Label $tD (T 'lbl_debugsendhint') 10 164 920 36
$lblDebugSendHint.Anchor = 'Top,Left,Right'
Refresh-PortCombo $script:cmbPortD
$tD.AutoScrollMinSize = New-Object System.Drawing.Size(0, 390)

# ---------------- onglet Calibration codeurs (barres en temps reel + correction sens/sensibilite) ----------------
$tC = New-Tab (T 'tab_encal')
New-Label $tC (T 'sec_encal') 10 8 600 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tC (T 'lbl_encalhint') 10 28 1000 34 | Out-Null
New-Label $tC (T 'lbl_measureport') 10 70 100 | Out-Null
$script:cmbPortC = New-Object System.Windows.Forms.ComboBox
$script:cmbPortC.Location = New-Object System.Drawing.Point(115, 67); $script:cmbPortC.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortC.DropDownStyle = 'DropDownList'
$tC.Controls.Add($script:cmbPortC)
New-Btn $tC (T 'btn_refreshport') 265 66 150 24 { Refresh-SkrPorts } | Out-Null
$lblCalStatus = New-Label $tC (T 'status_encaloff') 640 70 390
$lblCalStatus.ForeColor = [System.Drawing.Color]::Gray
$script:CalActive = $false
$script:CalRxBuf = ''
$script:CalZero = @(0, 0); $script:CalLast = @($null, $null); $script:CalLastDelta = @(0, 0)
$script:CalBack = @(0, 0); $script:CalSpan = @(50, 50); $script:CalCount = @(0, 0)
$script:CalKeepAt = [DateTime]::MinValue
$script:CalBar = @($null, $null); $script:CalFill = @($null, $null); $script:CalVal = @($null, $null)
$script:CalRev = @($null, $null); $script:CalSens = @($null, $null)

function Reset-CalPlayer([int]$i) {
  $script:CalZero[$i] = $script:CalCount[$i]; $script:CalBack[$i] = 0; $script:CalSpan[$i] = 50; $script:CalLastDelta[$i] = 0
  if ($script:CalFill[$i]) { $script:CalFill[$i].Size = New-Object System.Drawing.Size(0, 24) }
}
function Update-Cal([int]$i, [int64]$count, [int]$sens, [int]$rev) {
  $script:CalCount[$i] = $count
  if ($null -ne $script:CalLast[$i]) {
    $step = $count - $script:CalLast[$i]
    if ($step -ne 0) {
      if ($script:CalLastDelta[$i] -ne 0 -and [math]::Sign($step) -ne [math]::Sign($script:CalLastDelta[$i])) { $script:CalBack[$i]++ }
      $script:CalLastDelta[$i] = $step
    }
  } else { $script:CalZero[$i] = $count }
  $script:CalLast[$i] = $count
  $d = $count - $script:CalZero[$i]
  if ([math]::Abs($d) -gt $script:CalSpan[$i]) { $script:CalSpan[$i] = [math]::Abs($d) }
  $bar = $script:CalBar[$i]; $half = [int]($bar.ClientSize.Width / 2)
  $w = [int][math]::Round([math]::Abs($d) / $script:CalSpan[$i] * ($half - 1))
  $fill = $script:CalFill[$i]
  $fill.Location = if ($d -ge 0) { New-Object System.Drawing.Point($half, 0) } else { New-Object System.Drawing.Point(($half - $w), 0) }
  $fill.Size = New-Object System.Drawing.Size($w, 24)
  $arrow = if ($script:CalLastDelta[$i] -gt 0) { '->' } elseif ($script:CalLastDelta[$i] -lt 0) { '<-' } else { '.' }
  $script:CalVal[$i].Text = (T 'lbl_encalvalue' @($d, $arrow, $script:CalBack[$i], $sens, $rev))
  $script:CalVal[$i].ForeColor = if ($script:CalBack[$i] -gt 0) { [System.Drawing.Color]::DarkOrange } else { [System.Drawing.Color]::Black }
}

$calApplyClick = {
  $i = [int]$this.Tag; $n = $i + 1
  $rev = [int]$script:CalRev[$i].Checked; $sens = [int]$script:CalSens[$i].Value
  if ($script:CalActive -and $script:SkrPort -and $script:SkrPort.IsOpen) {
    try { $script:SkrPort.WriteLine("SET I$n $rev"); $script:SkrPort.WriteLine("SET S$n $sens") } catch {}
  }
  # Report dans l'onglet Reglages SKR et dans la config : la prochaine compilation garde ces valeurs.
  if ($i -eq 0) { $cRevJ1.Checked = [bool]$rev; $nSensJ1.Value = $sens; $script:Cfg.revJ1 = $rev; $script:Cfg.sensJ1 = $sens }
  else { $cRevJ2.Checked = [bool]$rev; $nSensJ2.Value = $sens; $script:Cfg.revJ2 = $rev; $script:Cfg.sensJ2 = $sens }
  Save-Cfg
  Reset-CalPlayer $i
  $lblCalStatus.Text = (T 'status_encalapplied' $n); $lblCalStatus.ForeColor = [System.Drawing.Color]::DarkGreen
}
$calZeroClick = { Reset-CalPlayer ([int]$this.Tag) }

for ($i = 0; $i -lt 2; $i++) {
  $y = 108 + $i * 96
  New-Label $tC (T 'lbl_encalplayer' ($i + 1)) 10 ($y + 4) 95 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
  $bar = New-Object System.Windows.Forms.Panel
  $bar.Location = New-Object System.Drawing.Point(110, $y); $bar.Size = New-Object System.Drawing.Size(420, 26)
  $bar.BorderStyle = 'FixedSingle'; $bar.BackColor = [System.Drawing.Color]::Gainsboro
  $mid = New-Object System.Windows.Forms.Panel
  $mid.BackColor = [System.Drawing.Color]::DimGray; $mid.Size = New-Object System.Drawing.Size(2, 24)
  $mid.Location = New-Object System.Drawing.Point(([int]($bar.ClientSize.Width / 2) - 1), 0)
  $fill = New-Object System.Windows.Forms.Panel
  $fill.BackColor = [System.Drawing.Color]::SeaGreen; $fill.Size = New-Object System.Drawing.Size(0, 24)
  $bar.Controls.Add($mid); $bar.Controls.Add($fill); $mid.BringToFront()
  $tC.Controls.Add($bar)
  $script:CalBar[$i] = $bar; $script:CalFill[$i] = $fill
  $script:CalVal[$i] = New-Label $tC (T 'lbl_encalvalue' @(0, '.', 0, '-', '-')) 545 ($y + 4) 490
  $revVal = if ($i -eq 0) { $script:Cfg.revJ1 } else { $script:Cfg.revJ2 }
  $sensVal = if ($i -eq 0) { $script:Cfg.sensJ1 } else { $script:Cfg.sensJ2 }
  $script:CalRev[$i] = New-Chk $tC (T 'chk_encalrev') 110 ($y + 36) 170 ([int]$revVal -eq 1)
  New-Label $tC (T 'lbl_encalsens') 290 ($y + 39) 150 | Out-Null
  $script:CalSens[$i] = New-Num $tC 445 ($y + 36) 1 500 0 $sensVal
  $ba = New-Btn $tC (T 'btn_encalapply') 545 ($y + 33) 180 28 $calApplyClick; $ba.Tag = $i
  $bz = New-Btn $tC (T 'btn_encalzero') 735 ($y + 33) 150 28 $calZeroClick; $bz.Tag = $i
}

function Stop-EncCal {
  if ($script:CalTimer) { $script:CalTimer.Stop() }
  if ($script:SkrPort -and $script:SkrPort.IsOpen) { try { $script:SkrPort.WriteLine('ENC 0'); $script:SkrPort.WriteLine('RESUME') } catch {} }
  $script:CalActive = $false
  Close-SkrPort
  if ($btnCalConn) { $btnCalConn.Text = (T 'btn_encalstart') }
  $lblCalStatus.Text = (T 'status_encaloff'); $lblCalStatus.ForeColor = [System.Drawing.Color]::Gray
}
function Start-EncCal {
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return }
  $portOverride = if ($script:cmbPortC.SelectedItem) { [string]$script:cmbPortC.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return }
  # PAUSE : les raquettes ne bougent pas pendant le test, mais les compteurs des codeurs continuent.
  try { $sp.DiscardInBuffer(); $sp.WriteLine('PAUSE'); Start-Sleep -Milliseconds 200; $sp.WriteLine('ENC 1') } catch {}
  $script:CalKeepAt = Get-Date; $script:CalRxBuf = ''
  $script:CalLast = @($null, $null); $script:CalBack = @(0, 0); $script:CalSpan = @(50, 50); $script:CalLastDelta = @(0, 0)
  $script:CalActive = $true
  $script:CalTimer.Start()
  $btnCalConn.Text = (T 'btn_encalstop')
  $lblCalStatus.Text = (T 'status_encalon'); $lblCalStatus.ForeColor = [System.Drawing.Color]::DarkGreen
}
$script:CalTimer = New-Object System.Windows.Forms.Timer
$script:CalTimer.Interval = 100
$script:CalTimer.Add_Tick({
  if (-not $script:SkrPort -or -not $script:SkrPort.IsOpen) { Stop-EncCal; return }
  if (((Get-Date) - $script:CalKeepAt).TotalSeconds -ge 2) { try { $script:SkrPort.WriteLine('ENC 1') } catch {}; $script:CalKeepAt = Get-Date }
  $chunk = $null
  try { $chunk = $script:SkrPort.ReadExisting() } catch { return }
  if (-not $chunk) { return }
  $script:CalRxBuf += $chunk
  if ($script:CalRxBuf.Length -gt 8000) { $script:CalRxBuf = $script:CalRxBuf.Substring($script:CalRxBuf.Length - 2000) }
  while ($script:CalRxBuf.IndexOf("`n") -ge 0) {
    $idx = $script:CalRxBuf.IndexOf("`n")
    $line = $script:CalRxBuf.Substring(0, $idx).TrimEnd("`r")
    $script:CalRxBuf = $script:CalRxBuf.Substring($idx + 1)
    if ($line -match '^ENC J1=(-?\d+) J2=(-?\d+) S1=(\d+) S2=(\d+) I1=(\d) I2=(\d)') {
      $c1 = [int64]$Matches[1]; $c2 = [int64]$Matches[2]; $s1 = [int]$Matches[3]; $s2 = [int]$Matches[4]; $r1 = [int]$Matches[5]; $r2 = [int]$Matches[6]
      Update-Cal 0 $c1 $s1 $r1
      Update-Cal 1 $c2 $s2 $r2
    } elseif ($line -like '*PAUSE requise*' -or $line -like 'VALEUR INVALIDE*' -or $line -like 'ARRET*') {
      $lblCalStatus.Text = $line; $lblCalStatus.ForeColor = [System.Drawing.Color]::DarkRed
    }
  }
})
$btnCalConn = New-Btn $tC (T 'btn_encalstart') 425 66 205 26 { if ($script:CalActive) { Stop-EncCal } else { Start-EncCal } }
Refresh-PortCombo $script:cmbPortC
$tC.AutoScrollMinSize = New-Object System.Drawing.Size(0, 310)

# ---------------- onglet Test vitesse (firmware de test separe skr_speed, le jeu n'est pas modifie) ----------------
$tV = New-Tab (T 'tab_speed')
New-Label $tV (T 'sec_speedtest') 10 8 600 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
$lblSpeedWarn = New-Label $tV (T 'lbl_speedwarn') 10 28 1000 34
$lblSpeedWarn.ForeColor = [System.Drawing.Color]::DarkRed
New-Btn $tV (T 'btn_speedcompile') 10 66 300 30 { Start-Build $script:SkrDir 'skr_speed' 'TEST_vitesse' 'SKR' '' } | Out-Null
New-Label $tV (T 'lbl_measureport') 330 73 100 | Out-Null
$script:cmbPortV = New-Object System.Windows.Forms.ComboBox
$script:cmbPortV.Location = New-Object System.Drawing.Point(435, 70); $script:cmbPortV.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortV.DropDownStyle = 'DropDownList'
$tV.Controls.Add($script:cmbPortV)
New-Btn $tV (T 'btn_refreshport') 585 69 150 24 { Refresh-SkrPorts } | Out-Null

New-Label $tV (T 'lbl_speedaxis') 10 112 200 | Out-Null
$cmbSpeedAxis = New-Object System.Windows.Forms.ComboBox
$cmbSpeedAxis.Location = New-Object System.Drawing.Point(215, 109); $cmbSpeedAxis.Size = New-Object System.Drawing.Size(260, 22)
$cmbSpeedAxis.DropDownStyle = 'DropDownList'
foreach ($k in @('speed_axis_x', 'speed_axis_e0', 'speed_axis_y', 'speed_axis_z')) { [void]$cmbSpeedAxis.Items.Add((T $k)) }
$cmbSpeedAxis.SelectedIndex = 2
$tV.Controls.Add($cmbSpeedAxis)
$script:SpeedAxisCodes = @('X', 'E0', 'Y', 'Z')

New-Label $tV (T 'lbl_speedvel') 10 146 200 | Out-Null
$nSpeedVel = New-Num $tV 215 144 1 62 1 30
$lblSpeedVelConv = New-Label $tV '' 315 146 160
New-Label $tV (T 'lbl_speedacc') 490 146 200 | Out-Null
$nSpeedAcc = New-Num $tV 695 144 0.3 25 1 1
$lblSpeedAccConv = New-Label $tV '' 795 146 230
New-Label $tV (T 'lbl_speedstroke') 10 180 200 | Out-Null
$nSpeedStroke = New-Num $tV 215 178 20 520 0 300
New-Label $tV (T 'lbl_speedcycles') 490 180 200 | Out-Null
$nSpeedCycles = New-Num $tV 695 178 1 50 0 5
function Update-SpeedConv {
  $lblSpeedVelConv.Text = (T 'lbl_speedconv' ([int][math]::Round([double]$nSpeedVel.Value * 800)))
  $lblSpeedAccConv.Text = (T 'lbl_speedaccconv' ([int][math]::Round([double]$nSpeedAcc.Value * 80000)))
}
$nSpeedVel.Add_ValueChanged({ Update-SpeedConv }); $nSpeedAcc.Add_ValueChanged({ Update-SpeedConv }); Update-SpeedConv

# Valeurs par defaut = celles du firmware du jeu, lues dans les sources (safe_playfield.h) et dans
# les reglages du Studio (acceleration du jeu, courses des axes) : jamais de valeur recopiee a la main.
$nSpeedAcc.DecimalPlaces = 2; $nSpeedAcc.Minimum = 0.25
function Get-GameSpeedDefaults {
  return @{ ballY = [double]$nBallY.Value; ballZ = [double]$nBallZ.Value; paddle = [double]$nPaddleSteps.Value
            accel = $(if ($nAccel) { [double]$nAccel.Value } else { [double]$script:Cfg.accel }) }
}
function Set-SpeedDefaults {
  $g = Get-GameSpeedDefaults
  $code = $script:SpeedAxisCodes[$cmbSpeedAxis.SelectedIndex]
  $steps = switch ($code) { 'Y' { $g.ballY } 'Z' { $g.ballZ } default { $g.paddle } }
  $travelMm = switch ($code) { 'X' { [double]$script:Cfg.travelXmm } 'Y' { [double]$script:Cfg.travelYmm } 'Z' { [double]$script:Cfg.travelZmm } default { [double]$script:Cfg.travelE0mm } }
  $maxStroke = [math]::Max(20, [math]::Floor($travelMm - 20))
  $acc = [math]::Min([math]::Max($g.accel / 80000.0, [double]$nSpeedAcc.Minimum), [double]$nSpeedAcc.Maximum)
  $vel = [math]::Min([math]::Max($steps / 800.0, [double]$nSpeedVel.Minimum), [double]$nSpeedVel.Maximum)
  # Course : assez longue pour accelerer jusqu'a la vitesse du jeu puis freiner, sans depasser l'axe.
  $rampMm = ($steps * $steps - 1000000.0) / (2.0 * $acc * 80000.0) / 80.0
  $stroke = [math]::Min([math]::Max([math]::Round(2 * $rampMm + 50), 20), $maxStroke)
  $nSpeedStroke.Maximum = $maxStroke
  $nSpeedVel.Value = [decimal][math]::Round($vel, 1)
  $nSpeedAcc.Value = [decimal][math]::Round($acc, 2)
  $nSpeedStroke.Value = [decimal]$stroke
  $lblSpeedDefaults.Text = (T 'lbl_speeddefaults' @((Fmt ([math]::Round($g.ballY / 800.0, 2))), (Fmt ([math]::Round($g.ballZ / 800.0, 2))), (Fmt ([math]::Round($g.paddle / 800.0, 2))), (Fmt ([math]::Round($g.accel / 80000.0, 2))), [int]$maxStroke))
  Update-SpeedConv
}
$lblSpeedDefaults = New-Label $tV '' 10 306 1020 34
$lblSpeedDefaults.ForeColor = [System.Drawing.Color]::DimGray
New-Btn $tV (T 'btn_speeddefaults') 490 107 260 26 { Set-SpeedDefaults } | Out-Null
$cmbSpeedAxis.Add_SelectedIndexChanged({ Set-SpeedDefaults })
Set-SpeedDefaults

$lblSpeedResult = New-Label $tV (T 'speed_idle') 220 222 810 40
$lblSpeedResult.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold)
$lblSpeedResult.ForeColor = [System.Drawing.Color]::Gray
function Run-SpeedTest {
  if ($script:CalActive) { Stop-EncCal }
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return }
  $portOverride = if ($script:cmbPortV.SelectedItem) { [string]$script:cmbPortV.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return }
  $axis = $script:SpeedAxisCodes[$cmbSpeedAxis.SelectedIndex]
  $vel = [int][math]::Round([double]$nSpeedVel.Value * 800)
  $acc = [int][math]::Round([double]$nSpeedAcc.Value * 80000)
  $cmd = 'VT {0} {1} {2} {3} {4}' -f $axis, $vel, $acc, [int]$nSpeedStroke.Value, [int]$nSpeedCycles.Value
  Set-Busy $true
  $lblSpeedResult.Text = (T 'speed_running'); $lblSpeedResult.ForeColor = [System.Drawing.Color]::DarkOrange
  $txtLog.Clear(); $txtLog.AppendText('> ' + $cmd + "`r`n")
  try { $sp.DiscardInBuffer(); $sp.WriteLine($cmd) } catch { Set-Busy $false; $lblSpeedResult.Text = (T 'speed_fail'); $lblSpeedResult.ForeColor = [System.Drawing.Color]::DarkRed; return }
  $deadline = (Get-Date).AddMinutes(15)
  $final = $null
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r")
    $txtLog.AppendText($line + "`r`n")
    if ($line -like 'VT RESULTAT*') { $final = $line; break }
    if ($line -like 'VT ECHEC*' -or $line -like 'ARRET*' -or $line -like '*REFUSE*' -or $line -like 'COMMANDE INVALIDE*') { break }
  }
  Set-Busy $false
  Close-SkrPort
  if ($final -and ($final -match 'ATTEINT_PAS_S=(\d+).*PAS_PERDUS=(-?\d+)')) {
    $reached = [int]$Matches[1]; $lost = [int]$Matches[2]
    # Un decrochage perd au moins 4 pas entiers = 64 micro-pas ; en dessous = dispersion du contact StallGuard.
    $ok = [math]::Abs($lost) -lt 64
    $verdict = if ($ok) { (T 'speed_ok') } else { (T 'speed_lost') }
    $lblSpeedResult.Text = (T 'speed_result' @((Fmt ($reached / 800.0)), $reached, $lost, (Fmt ($lost / 80.0)), $verdict))
    $lblSpeedResult.ForeColor = if ($ok) { [System.Drawing.Color]::DarkGreen } else { [System.Drawing.Color]::DarkRed }
  } else {
    $lblSpeedResult.Text = (T 'speed_fail'); $lblSpeedResult.ForeColor = [System.Drawing.Color]::DarkRed
  }
}
New-Btn $tV (T 'btn_speedrun') 10 220 200 32 { Run-SpeedTest } | Out-Null
function Apply-SpeedToGame {
  $code = $script:SpeedAxisCodes[$cmbSpeedAxis.SelectedIndex]
  $steps = [int][math]::Round([double]$nSpeedVel.Value * 800)
  $limit = 46000  # balle et raquettes en 1/8 + SpreadCycle en jeu (moteur de pas a 48 kHz)
  if ($steps -gt $limit) { [System.Windows.Forms.MessageBox]::Show((T 'msg_speedtoohigh' $steps), 'Smash Makers Studio') | Out-Null; return }
  $axisName = $cmbSpeedAxis.SelectedItem
  $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_speedapplyq' @($steps, (Fmt ($steps / 800.0)), $axisName)), 'Smash Makers Studio', 'YesNo', 'Question')
  if ($r -ne 'Yes') { return }
  switch ($code) { 'Y' { $nBallY.Value = $steps } 'Z' { $nBallZ.Value = $steps } default { $nPaddleSteps.Value = $steps } }
  Read-UiToCfg
  $lblSpeedResult.Text = (T 'msg_speedapplied' @($steps, $axisName)); $lblSpeedResult.ForeColor = [System.Drawing.Color]::DarkGreen
  Set-SpeedDefaults
}
New-Btn $tV (T 'btn_speedapply') 760 107 260 26 { Apply-SpeedToGame } | Out-Null
New-Label $tV (T 'lbl_speedhint') 10 268 1020 34 | Out-Null
Refresh-PortCombo $script:cmbPortV
$tV.AutoScrollMinSize = New-Object System.Drawing.Size(0, 345)
# ---------------- onglet Test micro-pas 1/8 et 1/4 (meme firmware de test skr_speed, le jeu n'est pas modifie) ----------------
# Les allers-retours se font en 1/16, 1/8 ou 1/4 ; les prises d'origine et le controle des pas perdus restent en 1/16.
# Vitesses et accelerations toujours saisies en cm/s et m/s : la comparaison entre micro-pas se fait a vitesse reelle egale.
$tM = New-Tab (T 'tab_mstep')
New-Label $tM (T 'sec_mstep') 10 8 600 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
$lblMstepWarn = New-Label $tM (T 'lbl_mstepwarn') 10 28 1000 34
$lblMstepWarn.ForeColor = [System.Drawing.Color]::DarkRed
New-Btn $tM (T 'btn_speedcompile') 10 66 300 30 { Start-Build $script:SkrDir 'skr_speed' 'TEST_vitesse' 'SKR' '' } | Out-Null
New-Label $tM (T 'lbl_measureport') 330 73 100 | Out-Null
$script:cmbPortM = New-Object System.Windows.Forms.ComboBox
$script:cmbPortM.Location = New-Object System.Drawing.Point(435, 70); $script:cmbPortM.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortM.DropDownStyle = 'DropDownList'
$tM.Controls.Add($script:cmbPortM)
New-Btn $tM (T 'btn_refreshport') 585 69 150 24 { Refresh-SkrPorts } | Out-Null

New-Label $tM (T 'lbl_speedaxis') 10 112 200 | Out-Null
$cmbMstepAxis = New-Object System.Windows.Forms.ComboBox
$cmbMstepAxis.Location = New-Object System.Drawing.Point(215, 109); $cmbMstepAxis.Size = New-Object System.Drawing.Size(260, 22)
$cmbMstepAxis.DropDownStyle = 'DropDownList'
foreach ($k in @('speed_axis_x', 'speed_axis_e0', 'speed_axis_y', 'speed_axis_z')) { [void]$cmbMstepAxis.Items.Add((T $k)) }
$cmbMstepAxis.SelectedIndex = 0
$tM.Controls.Add($cmbMstepAxis)

New-Label $tM (T 'lbl_speedvel') 10 146 200 | Out-Null
$nMstepVel = New-Num $tM 215 144 1 150 1 37.5
New-Label $tM (T 'lbl_speedacc') 490 146 200 | Out-Null
$nMstepAcc = New-Num $tM 695 144 0.25 25 2 0.75
New-Label $tM (T 'lbl_speedstroke') 10 180 200 | Out-Null
$nMstepStroke = New-Num $tM 215 178 20 520 0 500
New-Label $tM (T 'lbl_speedcycles') 490 180 200 | Out-Null
$nMstepCycles = New-Num $tM 695 178 1 50 0 5

New-Label $tM (T 'lbl_mstepmodes') 10 214 200 | Out-Null
$chkMstep16 = New-Chk $tM '1/16' 215 212 70 $true
$chkMstep8 = New-Chk $tM '1/8' 295 212 70 $true
$chkMstep4 = New-Chk $tM '1/4' 375 212 70 $true
$chkMstepSpread = New-Chk $tM (T 'chk_mstepspread') 215 236 600 $false
# Courant moteur pendant les allers-retours : pour donner plus de couple a l'axe teste.
New-Label $tM (T 'lbl_mstepcurrent') 10 266 200 | Out-Null
$nMstepCurrent = New-Num $tM 215 264 200 2000 0 1200
$nMstepCurrent.Increment = 50
$lblMstepCurGame = New-Label $tM '' 315 266 300
$lblMstepCurGame.ForeColor = [System.Drawing.Color]::DimGray
function Get-MstepGameCurrentCtl {
  switch ($script:SpeedAxisCodes[$cmbMstepAxis.SelectedIndex]) { 'X' { $nXCurrent } 'E0' { $nE0Current } 'Y' { $nYCurrent } default { $nZCurrent } }
}
function Set-MstepCurrentDefault {
  $ctl = Get-MstepGameCurrentCtl
  $v = [double]$ctl.Value
  $nMstepCurrent.Value = [decimal][math]::Min([math]::Max($v, [double]$nMstepCurrent.Minimum), [double]$nMstepCurrent.Maximum)
  $lblMstepCurGame.Text = (T 'lbl_mstepcurgame' ([int]$v))
}
function Apply-MstepCurrentToGame {
  $ctl = Get-MstepGameCurrentCtl
  $ma = [int]$nMstepCurrent.Value
  if ($ma -lt [int]$ctl.Minimum -or $ma -gt [int]$ctl.Maximum) { [System.Windows.Forms.MessageBox]::Show((T 'msg_mstepcurrange' @([int]$ctl.Minimum, [int]$ctl.Maximum)), 'Smash Makers Studio') | Out-Null; return }
  $r = [System.Windows.Forms.MessageBox]::Show((T 'msg_mstepcurapplyq' @($ma, $cmbMstepAxis.SelectedItem)), 'Smash Makers Studio', 'YesNo', 'Question')
  if ($r -ne 'Yes') { return }
  $ctl.Value = [decimal]$ma
  Read-UiToCfg
  Set-MstepCurrentDefault
}
New-Btn $tM (T 'btn_mstepcurapply') 620 261 260 26 { Apply-MstepCurrentToGame } | Out-Null
$lblMstepConv = New-Label $tM '' 460 214 570

$lblMstepRes16 = New-Label $tM '' 220 300 810 22
$lblMstepRes8 = New-Label $tM '' 220 324 810 22
$lblMstepRes4 = New-Label $tM '' 220 348 810 22
foreach ($l in @($lblMstepRes16, $lblMstepRes8, $lblMstepRes4)) { $l.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold); $l.ForeColor = [System.Drawing.Color]::Gray }
$lblMstepRes16.Text = '1/16 : ' + (T 'speed_idle'); $lblMstepRes8.Text = '1/8 : ' + (T 'speed_idle'); $lblMstepRes4.Text = '1/4 : ' + (T 'speed_idle')

function Get-MstepMaxStroke {
  $code = $script:SpeedAxisCodes[$cmbMstepAxis.SelectedIndex]
  $travelMm = switch ($code) { 'X' { [double]$script:Cfg.travelXmm } 'Y' { [double]$script:Cfg.travelYmm } 'Z' { [double]$script:Cfg.travelZmm } default { [double]$script:Cfg.travelE0mm } }
  return [math]::Max(20, [math]::Floor($travelMm - 20))
}
function Update-MstepConv {
  $eq = [double]$nMstepVel.Value * 800
  $lblMstepConv.Text = (T 'lbl_mstepconv' @([int][math]::Round($eq), [int][math]::Round($eq / 2), [int][math]::Round($eq / 4)))
  $maxStroke = Get-MstepMaxStroke
  $nMstepStroke.Maximum = $maxStroke
}
# Valeurs de depart = celles du jeu pour l'axe choisi (vitesse de jeu, courant de jeu), lues dans l'onglet Reglages SKR.
function Set-MstepSpeedDefault {
  $code = $script:SpeedAxisCodes[$cmbMstepAxis.SelectedIndex]
  $steps = switch ($code) { 'Y' { [double]$nBallY.Value } 'Z' { [double]$nBallZ.Value } default { [double]$nPaddleSteps.Value } }
  $nMstepVel.Value = [decimal][math]::Min([math]::Max([math]::Round($steps / 800.0, 1), [double]$nMstepVel.Minimum), [double]$nMstepVel.Maximum)
  Update-MstepConv
  $nMstepStroke.Value = [decimal][math]::Min(500, [double]$nMstepStroke.Maximum)
}
$nMstepVel.Add_ValueChanged({ Update-MstepConv }); $cmbMstepAxis.Add_SelectedIndexChanged({ Set-MstepSpeedDefault; Set-MstepCurrentDefault })
# Rafraichir quand on ouvre l'onglet : les reglages de jeu ont pu changer entre-temps.
$tabs.Add_SelectedIndexChanged({ if ($tabs.SelectedTab -eq $tM) { Set-MstepSpeedDefault; Set-MstepCurrentDefault } elseif ($tabs.SelectedTab -eq $tV) { Set-SpeedDefaults } })
Set-MstepSpeedDefault; Set-MstepCurrentDefault

# Envoie une commande VT et attend la ligne de resultat. Retourne @{ final ; stopped }.
function Invoke-MstepVt($sp, [string]$cmd) {
  $txtLog.AppendText('> ' + $cmd + "`r`n")
  try { $sp.DiscardInBuffer(); $sp.WriteLine($cmd) } catch { return @{ final = $null; stopped = $true } }
  $deadline = (Get-Date).AddMinutes(15)
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r")
    $txtLog.AppendText($line + "`r`n")
    if ($line -like 'VT RESULTAT*') { return @{ final = $line; stopped = $false } }
    if ($line -like 'ARRET*') { return @{ final = $null; stopped = $true } }
    if ($line -like 'VT ECHEC*' -or $line -like '*REFUSE*' -or $line -like 'COMMANDE INVALIDE*') { return @{ final = $null; stopped = $false } }
  }
  return @{ final = $null; stopped = $true }
}
function Run-MstepTest {
  if ($script:CalActive) { Stop-EncCal }
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return }
  $modes = @()
  if ($chkMstep16.Checked) { $modes += 16 }
  if ($chkMstep8.Checked) { $modes += 8 }
  if ($chkMstep4.Checked) { $modes += 4 }
  if ($modes.Count -eq 0) { [System.Windows.Forms.MessageBox]::Show((T 'msg_mstepnone'), 'Smash Makers Studio') | Out-Null; return }
  $portOverride = if ($script:cmbPortM.SelectedItem) { [string]$script:cmbPortM.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return }
  $axis = $script:SpeedAxisCodes[$cmbMstepAxis.SelectedIndex]
  $vel = [int][math]::Round([double]$nMstepVel.Value * 800)
  $acc = [int][math]::Round([double]$nMstepAcc.Value * 80000)
  $labels = @{ 16 = $lblMstepRes16; 8 = $lblMstepRes8; 4 = $lblMstepRes4 }
  foreach ($m in @(16, 8, 4)) { $labels[$m].Text = ('1/{0} : ' -f $m) + $(if ($modes -contains $m) { (T 'mstep_wait') } else { (T 'mstep_skipped') }); $labels[$m].ForeColor = [System.Drawing.Color]::Gray }
  Set-Busy $true
  $txtLog.Clear()
  $stopAll = $false
  foreach ($m in $modes) {
    $lbl = $labels[$m]
    if ($stopAll) { $lbl.Text = ('1/{0} : ' -f $m) + (T 'mstep_notrun'); continue }
    if ($vel / (16 / $m) -gt 50000) { $lbl.Text = ('1/{0} : ' -f $m) + (T 'mstep_toofast' @([math]::Round(50000 * (16 / $m) / 800.0, 1))); $lbl.ForeColor = [System.Drawing.Color]::DimGray; continue }
    $lbl.Text = ('1/{0} : ' -f $m) + (T 'speed_running'); $lbl.ForeColor = [System.Drawing.Color]::DarkOrange
    [System.Windows.Forms.Application]::DoEvents()
    $chop = if ($chkMstepSpread.Checked) { 1 } else { 0 }
    $cmd = 'VT {0} {1} {2} {3} {4} {5} {6} {7}' -f $axis, $vel, $acc, [int]$nMstepStroke.Value, [int]$nMstepCycles.Value, $m, $chop, [int]$nMstepCurrent.Value
    $r = Invoke-MstepVt $sp $cmd
    if ($r.final -and ($r.final -match 'ATTEINT_PAS_S=(\d+).*PAS_PERDUS=(-?\d+)')) {
      $reached = [int]$Matches[1]; $lost = [int]$Matches[2]
      $ok = [math]::Abs($lost) -lt 64
      $verdict = if ($ok) { (T 'speed_ok') } else { (T 'speed_lost') }
      $lbl.Text = ('1/{0} : ' -f $m) + (T 'speed_result' @((Fmt ($reached / 800.0)), $reached, $lost, (Fmt ($lost / 80.0)), $verdict))
      $lbl.ForeColor = if ($ok) { [System.Drawing.Color]::DarkGreen } else { [System.Drawing.Color]::DarkRed }
    } else {
      $lbl.Text = ('1/{0} : ' -f $m) + $(if ($r.stopped) { (T 'mstep_stopped') } else { (T 'speed_fail') })
      $lbl.ForeColor = [System.Drawing.Color]::DarkRed
      if ($r.stopped) { $stopAll = $true }
    }
  }
  Set-Busy $false
  Close-SkrPort
}
New-Btn $tM (T 'btn_msteprun') 10 298 200 32 { Run-MstepTest } | Out-Null
New-Label $tM (T 'lbl_mstephint') 10 380 1020 52 | Out-Null
Refresh-PortCombo $script:cmbPortM
$tM.AutoScrollMinSize = New-Object System.Drawing.Size(0, 440)
# ---------------- onglet Test rebonds arrondis (firmware de test separe skr_rebond, le jeu n'est pas modifie) ----------------
# Principe de Mark Polak (table Atari) : Y et Z suivent chacun leur propre rampe, aucun demi-tour instantane.
# Saisie en cm/s et m/s2 ; le firmware recoit des pas 1/16 (80 pas/mm).
$tB = New-Tab (T 'tab_bounce')
New-Label $tB (T 'sec_bounce') 10 8 700 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
$lblBounceWarn = New-Label $tB (T 'lbl_bouncewarn') 10 28 1000 34
$lblBounceWarn.ForeColor = [System.Drawing.Color]::DarkRed
New-Btn $tB (T 'btn_bouncecompile') 10 66 300 30 { Start-Build $script:SkrDir 'skr_rebond' 'TEST_rebond' 'SKR' '' } | Out-Null
New-Label $tB (T 'lbl_measureport') 330 73 100 | Out-Null
$script:cmbPortB = New-Object System.Windows.Forms.ComboBox
$script:cmbPortB.Location = New-Object System.Drawing.Point(435, 70); $script:cmbPortB.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortB.DropDownStyle = 'DropDownList'
$tB.Controls.Add($script:cmbPortB)
New-Btn $tB (T 'btn_refreshport') 585 69 150 24 { Refresh-SkrPorts } | Out-Null

New-Label $tB (T 'lbl_bouncevy') 10 112 200 | Out-Null
$nBounceVy = New-Num $tB 215 110 1.25 57.5 2 50
New-Label $tB (T 'lbl_bouncevz') 490 112 200 | Out-Null
$nBounceVz = New-Num $tB 695 110 1.25 57.5 2 50
New-Label $tB (T 'lbl_bounceay') 10 146 200 | Out-Null
$nBounceAy = New-Num $tB 215 144 0.25 25 2 1.5
New-Label $tB (T 'lbl_bounceaz') 490 146 200 | Out-Null
$nBounceAz = New-Num $tB 695 144 0.25 25 2 1.5
New-Label $tB (T 'lbl_bouncecy') 10 180 200 | Out-Null
$nBounceCy = New-Num $tB 215 178 50 2000 0 450
New-Label $tB (T 'lbl_bouncecz') 490 180 200 | Out-Null
$nBounceCz = New-Num $tB 695 178 50 2000 0 350
New-Label $tB (T 'lbl_bouncemay') 10 214 200 | Out-Null
$nBounceMaY = New-Num $tB 215 212 200 2000 0 1200
New-Label $tB (T 'lbl_bouncemaz') 490 214 200 | Out-Null
$nBounceMaZ = New-Num $tB 695 212 200 2000 0 2000
New-Label $tB (T 'lbl_bouncesec') 10 248 200 | Out-Null
$nBounceSec = New-Num $tB 215 246 5 300 0 30
$lblBounceRound = New-Label $tB '' 10 280 1020 22
$lblBounceRes = New-Label $tB '' 220 318 810 44
$lblBounceRes.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold); $lblBounceRes.ForeColor = [System.Drawing.Color]::Gray
$lblBounceRes.Text = (T 'speed_idle')

# Course max : la balle reste a 45 mm des butees de chaque cote (marge de securite du firmware).
function Update-BounceLimits {
  $maxY = [math]::Max(50, [math]::Floor(2 * ([math]::Floor([double]$script:Cfg.travelYmm * 80 / 2) - 3600) / 80))
  $maxZ = [math]::Max(50, [math]::Floor(2 * ([math]::Floor([double]$script:Cfg.travelZmm * 80 / 2) - 3600) / 80))
  $nBounceCy.Maximum = $maxY; $nBounceCz.Maximum = $maxZ
}
# Arrondi de chaque rebond : distance de freinage v^2/(2a) et duree du demi-tour 2v/a.
function Update-BounceRound {
  $vy = [double]$nBounceVy.Value / 100; $vz = [double]$nBounceVz.Value / 100
  $ay = [double]$nBounceAy.Value; $az = [double]$nBounceAz.Value
  $dy = 1000 * $vy * $vy / (2 * $ay); $dz = 1000 * $vz * $vz / (2 * $az)
  $ty = 2000 * $vy / $ay; $tz = 2000 * $vz / $az
  $lblBounceRound.Text = (T 'lbl_bounceround' @((Fmt ([math]::Round($dy, 1))), [int][math]::Round($ty), (Fmt ([math]::Round($dz, 1))), [int][math]::Round($tz)))
}
# Valeurs de depart = vitesses et courants du jeu (onglet Reglages SKR).
function Set-BounceDefaults {
  Update-BounceLimits
  $nBounceVy.Value = [decimal][math]::Min([math]::Max([math]::Round([double]$nBallY.Value / 800.0, 2), 1.25), 57.5)
  $nBounceVz.Value = [decimal][math]::Min([math]::Max([math]::Round([double]$nBallZ.Value / 800.0, 2), 1.25), 57.5)
  $nBounceMaY.Value = [decimal][math]::Min([math]::Max([double]$nYCurrent.Value, 200), 2000)
  $nBounceMaZ.Value = [decimal][math]::Min([math]::Max([double]$nZCurrent.Value, 200), 2000)
  if ([double]$nBounceCy.Value -gt [double]$nBounceCy.Maximum) { $nBounceCy.Value = $nBounceCy.Maximum }
  if ([double]$nBounceCz.Value -gt [double]$nBounceCz.Maximum) { $nBounceCz.Value = $nBounceCz.Maximum }
  Update-BounceRound
}
foreach ($n in @($nBounceVy, $nBounceVz, $nBounceAy, $nBounceAz)) { $n.Add_ValueChanged({ Update-BounceRound }) }
$tabs.Add_SelectedIndexChanged({ if ($tabs.SelectedTab -eq $tB) { Set-BounceDefaults } })
Set-BounceDefaults

function Run-BounceTest {
  if ($script:CalActive) { Stop-EncCal }
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return }
  $portOverride = if ($script:cmbPortB.SelectedItem) { [string]$script:cmbPortB.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return }
  $vy = [int][math]::Round([double]$nBounceVy.Value * 800); $vz = [int][math]::Round([double]$nBounceVz.Value * 800)
  $ay = [int][math]::Round([double]$nBounceAy.Value * 80000); $az = [int][math]::Round([double]$nBounceAz.Value * 80000)
  $cmd = 'VR {0} {1} {2} {3} {4} {5} {6} {7} {8}' -f $vy, $vz, $ay, $az, [int]$nBounceCy.Value, [int]$nBounceCz.Value, [int]$nBounceSec.Value, [int]$nBounceMaY.Value, [int]$nBounceMaZ.Value
  Set-Busy $true
  $txtLog.Clear()
  $lblBounceRes.Text = (T 'bounce_running'); $lblBounceRes.ForeColor = [System.Drawing.Color]::DarkOrange
  [System.Windows.Forms.Application]::DoEvents()
  $txtLog.AppendText('> ' + $cmd + "`r`n")
  $final = $null; $stopped = $false
  try { $sp.DiscardInBuffer(); $sp.WriteLine($cmd) } catch { $stopped = $true }
  $deadline = (Get-Date).AddMinutes(20)
  while (-not $stopped -and (Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { $stopped = $true; break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r")
    $txtLog.AppendText($line + "`r`n")
    if ($line -like 'VR RESULTAT*') { $final = $line; break }
    if ($line -like 'ARRET*') { $stopped = $true; break }
    if ($line -like 'VR ECHEC*' -or $line -like '*REFUSE*' -or $line -like 'COMMANDE INVALIDE*') { break }
  }
  if ($final -and ($final -match 'REBONDS_Y=(\d+) REBONDS_Z=(\d+).*Y_ECART_PROCHE=(-?\d+) Z_ECART_PROCHE=(-?\d+)')) {
    $by = $Matches[1]; $bz = $Matches[2]; $ly = [int]$Matches[3]; $lz = [int]$Matches[4]
    $ok = ([math]::Abs($ly) -lt 64) -and ([math]::Abs($lz) -lt 64)
    $verdict = if ($ok) { (T 'speed_ok') } else { (T 'speed_lost') }
    $lblBounceRes.Text = (T 'bounce_result' @($ly, (Fmt ($ly / 80.0)), $lz, (Fmt ($lz / 80.0)), $by, $bz, $verdict))
    $lblBounceRes.ForeColor = if ($ok) { [System.Drawing.Color]::DarkGreen } else { [System.Drawing.Color]::DarkRed }
  } else {
    $lblBounceRes.Text = if ($stopped) { (T 'mstep_stopped') } else { (T 'speed_fail') }
    $lblBounceRes.ForeColor = [System.Drawing.Color]::DarkRed
  }
  Set-Busy $false
  Close-SkrPort
}
New-Btn $tB (T 'btn_bouncerun') 10 318 200 32 { Run-BounceTest } | Out-Null
New-Label $tB (T 'lbl_bouncehint') 10 372 1020 70 | Out-Null
Refresh-PortCombo $script:cmbPortB
$tB.AutoScrollMinSize = New-Object System.Drawing.Size(0, 450)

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
$form.Add_FormClosing({ Read-UiToCfg; try { if ($script:DebugTimer) { $script:DebugTimer.Stop() } } catch {}; try { if ($script:CalTimer) { $script:CalTimer.Stop() }; if ($script:CalActive -and $script:SkrPort -and $script:SkrPort.IsOpen) { $script:SkrPort.WriteLine('ENC 0'); $script:SkrPort.WriteLine('RESUME') } } catch {}; try { Close-SkrPort } catch {} })
[void]$form.ShowDialog()
if ($script:Restart) {
  Start-Process -FilePath 'powershell.exe' -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-STA','-WindowStyle','Hidden','-File',('"{0}"' -f $PSCommandPath)
}
