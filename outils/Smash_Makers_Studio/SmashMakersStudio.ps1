# =====================================================================
#  SMASH MAKERS STUDIO - reglages, tests et compilation .bin (SKR + ESP32)
#  Rien d'autre a telecharger : PlatformIO s'installe tout seul au premier lancement (Internet requis).
# =====================================================================
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
# Controles dessines pour le theme sombre (cartes et boutons arrondis, jauges, pastilles) : compiles au lancement.
Add-Type -ReferencedAssemblies System.Windows.Forms, System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
namespace SmashUi {
  public static class G {
    public static GraphicsPath Round(Rectangle r, int rad) {
      GraphicsPath p = new GraphicsPath(); int d = rad * 2;
      if (d > r.Height) d = r.Height; if (d > r.Width) d = r.Width;
      if (d < 2) { p.AddRectangle(r); return p; }
      p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
      p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90); p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
      p.CloseFigure(); return p;
    }
    public static Color Shift(Color c, int a) {
      return Color.FromArgb(c.A, Math.Max(0, Math.Min(255, c.R + a)), Math.Max(0, Math.Min(255, c.G + a)), Math.Max(0, Math.Min(255, c.B + a)));
    }
    public static Color ParentBack(Control c) { return c.Parent != null ? c.Parent.BackColor : SystemColors.Control; }
  }
  public class RoundPanel : Panel {
    public int Radius = 12; public Color BorderColor = Color.Empty;
    public RoundPanel() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw | ControlStyles.UserPaint, true); }
    protected override void OnPaintBackground(PaintEventArgs e) {
      Graphics g = e.Graphics; g.Clear(G.ParentBack(this)); g.SmoothingMode = SmoothingMode.AntiAlias;
      using (GraphicsPath p = G.Round(new Rectangle(0, 0, Width - 1, Height - 1), Radius)) {
        using (SolidBrush b = new SolidBrush(BackColor)) g.FillPath(b, p);
        if (BorderColor != Color.Empty) using (Pen pen = new Pen(BorderColor, 1f)) g.DrawPath(pen, p);
      }
    }
  }
  public class RoundButton : Button {
    public int Radius = 8; public string Icon = ""; public Color BorderColor = Color.Empty;
    bool hover, down;
    public RoundButton() {
      SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
      FlatStyle = FlatStyle.Flat; FlatAppearance.BorderSize = 0; Cursor = Cursors.Hand;
    }
    protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { hover = false; down = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnMouseDown(MouseEventArgs e) { down = true; Invalidate(); base.OnMouseDown(e); }
    protected override void OnMouseUp(MouseEventArgs e) { down = false; Invalidate(); base.OnMouseUp(e); }
    protected override void OnPaint(PaintEventArgs e) {
      Graphics g = e.Graphics; g.Clear(G.ParentBack(this)); g.SmoothingMode = SmoothingMode.AntiAlias;
      Color f = BackColor;
      if (!Enabled) f = G.Shift(f, -12); else if (down) f = G.Shift(f, -10); else if (hover) f = G.Shift(f, 16);
      using (GraphicsPath p = G.Round(new Rectangle(0, 0, Width - 1, Height - 1), Radius)) {
        using (SolidBrush b = new SolidBrush(f)) g.FillPath(b, p);
        if (BorderColor != Color.Empty) using (Pen pen = new Pen(BorderColor, 1f)) g.DrawPath(pen, p);
      }
      Color fc = Enabled ? ForeColor : G.Shift(ForeColor, -90);
      if (!string.IsNullOrEmpty(Icon)) {
        using (Font fi = new Font("Segoe MDL2 Assets", Font.Size)) {
          TextFormatFlags fl = TextFormatFlags.VerticalCenter | TextFormatFlags.NoPadding | TextFormatFlags.SingleLine;
          Size si = TextRenderer.MeasureText(g, Icon, fi, Size.Empty, fl);
          Size st = TextRenderer.MeasureText(g, Text, Font, Size.Empty, fl);
          int x = (Width - si.Width - 8 - st.Width) / 2; if (x < 4) x = 4;
          TextRenderer.DrawText(g, Icon, fi, new Rectangle(x, 1, si.Width + 2, Height), fc, fl);
          TextRenderer.DrawText(g, Text, Font, new Rectangle(x + si.Width + 8, 0, st.Width + 4, Height), fc, fl);
        }
      } else {
        TextRenderer.DrawText(g, Text, Font, new Rectangle(4, 0, Width - 8, Height), fc,
          TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak);
      }
    }
  }
  public class Gauge : Control {
    public int Value = 0; public Color Fill = Color.Cyan; public Color Track = Color.DimGray;
    public Gauge() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true); }
    protected override void OnPaint(PaintEventArgs e) {
      Graphics g = e.Graphics; g.Clear(G.ParentBack(this)); g.SmoothingMode = SmoothingMode.AntiAlias;
      int h = Height - 1; int r = h / 2;
      using (GraphicsPath p = G.Round(new Rectangle(0, 0, Width - 1, h), r)) using (SolidBrush b = new SolidBrush(Track)) g.FillPath(b, p);
      int v = Math.Max(0, Math.Min(100, Value));
      if (v > 0) {
        int w = Math.Max(h, (Width - 1) * v / 100);
        using (GraphicsPath p = G.Round(new Rectangle(0, 0, w, h), r)) using (SolidBrush b = new SolidBrush(Fill)) g.FillPath(b, p);
      }
    }
  }
  public class Chip : Label {
    public Color BorderColor = Color.Gray; public bool Dashed = false;
    public Chip() { SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true); AutoSize = false; }
    public void FitWidth() { Width = TextRenderer.MeasureText(Text, Font).Width + 24; }
    protected override void OnPaint(PaintEventArgs e) {
      Graphics g = e.Graphics; g.Clear(G.ParentBack(this)); g.SmoothingMode = SmoothingMode.AntiAlias;
      using (GraphicsPath p = G.Round(new Rectangle(1, 1, Width - 3, Height - 3), 7)) using (Pen pen = new Pen(BorderColor, 1.5f)) {
        if (Dashed) pen.DashStyle = DashStyle.Dash;
        if (BackColor != G.ParentBack(this)) using (SolidBrush b = new SolidBrush(BackColor)) g.FillPath(b, p);
        g.DrawPath(pen, p);
      }
      TextRenderer.DrawText(g, Text, Font, ClientRectangle, ForeColor, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis);
    }
  }
}
'@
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
  ballYSteps = 48000; ballZSteps = 48000; paddleSteps = 48000; ballAccelMs2 = 7.5; filmGame = 0
  matchTarget = 11; setsToWin = 2; aiLevel = 2; ballReturnCms = 50; ballReturnAccel = 6; paddleAccelMs2 = 0.75; paddleGain = 6; pointRecenter = 1; paddleMm = 60; volSmash = 65; volHockey = 65; volStrange = 65; hockeyMin = 3; hockeyGoalMm = 150; runoutClearMm = 10; ledSec1 = 15; ledSec2 = 15; ledSec3 = 15; ledSec4 = 15; ledSide1 = 0; ledSide2 = 1; ledSide3 = 2; ledSide4 = 3; ledRev1 = 0; ledRev2 = 0; ledRev3 = 0; ledRev4 = 0; ledTestLevel = 70; ledBgPct = 12; ledFlashPct = 100; ledFlashW = 40
  travelXmm = 550.0; travelYmm = 663.7375; travelZmm = 572.79; travelE0mm = 550.0
  serveMarginMm = 10
  edgeMarginMm = 0
  reboundExtraJ1mm = 0; reboundExtraJ2mm = 0
  gameCurrentZma = 2000
  gameCurrentXma = 1000; gameCurrentYma = 1000; gameCurrentE0ma = 1000
  forceZSpreadCycle = 0
  sgPctX = 78; sgPctY = 84; sgPctZ = 78; sgPctE0 = 78
  audioMaster = 65; audioCodec = 85
  lang = ''
  topMost = 1
  espSd = 1
}
# Couleurs et effets de la bande LED par jeu (0 Smash Makers, 1 Smash Hockey, 2 Strange Makers) : memes valeurs que SKR/src/led_theme.h.
$script:LedKeys = @('bgMode','bg','j1','j2','wall','hitMode','hitMs','width','pointMode','level')
$script:LedDefaults = @(
  [ordered]@{ bgMode = 0; bg = '100A01'; j1 = 'FF1A00'; j2 = 'FFA000'; wall = 'FFA020'; hitMode = 1; hitMs = 200; width = 5; pointMode = 0; level = 100 },
  [ordered]@{ bgMode = 0; bg = '041014'; j1 = '80E0FF'; j2 = '80E0FF'; wall = 'FFFFFF'; hitMode = 1; hitMs = 200; width = 5; pointMode = 0; level = 100 },
  [ordered]@{ bgMode = 0; bg = '140008'; j1 = 'FF0040'; j2 = 'FF0040'; wall = 'B000FF'; hitMode = 1; hitMs = 250; width = 6; pointMode = 0; level = 100 }
)
for ($g = 0; $g -lt 3; $g++) { foreach ($k in $script:LedKeys) { $script:Cfg["led$($g)_$k"] = $script:LedDefaults[$g][$k] } }
function Get-LedFlags {
  $parts = @()
  for ($g = 0; $g -lt 3; $g++) {
    foreach ($k in $script:LedKeys) {
      $v = $script:Cfg["led$($g)_$k"]
      $name = switch ($k) { 'bgMode' { 'BG_MODE' } 'bg' { 'BG' } 'j1' { 'J1' } 'j2' { 'J2' } 'wall' { 'WALL' } 'hitMode' { 'HIT_MODE' } 'hitMs' { 'HIT_MS' } 'width' { 'WIDTH' } 'pointMode' { 'POINT_MODE' } 'level' { 'LEVEL' } }
      if ($k -in @('bg','j1','j2','wall')) { $v = '0x' + ([string]$v).ToUpper() } else { $v = [int]$v }
      $parts += "-DLED_G$($g)_$name=$v"
    }
  }
  $parts += "-DLED_BG_PCT=$([int]$script:Cfg.ledBgPct) -DLED_FLASH_PCT=$([int]$script:Cfg.ledFlashPct) -DLED_FLASH_W=$([int]$script:Cfg.ledFlashW)"
  $parts -join ' '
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
  "-DREBOUND_EXTRA_J1_TENTHS=$([int][math]::Round([double]$c.reboundExtraJ1mm * 10)) -DREBOUND_EXTRA_J2_TENTHS=$([int][math]::Round([double]$c.reboundExtraJ2mm * 10)) " +
  "-DGAME_CURRENT_Z_MA=$([int]$c.gameCurrentZma) " +
  "-DGAME_CURRENT_X_MA=$([int]$c.gameCurrentXma) -DGAME_CURRENT_Y_MA=$([int]$c.gameCurrentYma) -DGAME_CURRENT_E0_MA=$([int]$c.gameCurrentE0ma) " +
  "-DFORCE_Z_SPREADCYCLE=$([int]$c.forceZSpreadCycle) " +
  "-DSG_CONTACT_PCT_X=$([int]$c.sgPctX) -DSG_CONTACT_PCT_Y=$([int]$c.sgPctY) -DSG_CONTACT_PCT_Z=$([int]$c.sgPctZ) -DSG_CONTACT_PCT_E0=$([int]$c.sgPctE0) " +
  "-DBALL_Y_MAX_STEPS=$([int]$c.ballYSteps) -DBALL_Z_MAX_STEPS=$([int]$c.ballZSteps) -DPADDLE_SPEED_STEPS=$([int]$c.paddleSteps) " +
  "-DBALL_ACCEL=$([int][math]::Round([double]$c.ballAccelMs2 * 80000)) -DFILM_GAME=$([int]$c.filmGame) -DAI_LEVEL=$([int]$c.aiLevel) -DBALL_RETURN_SPEED=$([int][math]::Round([double]$c.ballReturnCms * 800)) -DBALL_RETURN_ACCEL=$([int][math]::Round([double]$c.ballReturnAccel * 80000)) -DPADDLE_ACCEL=$([int][math]::Round([double]$c.paddleAccelMs2 * 80000)) -DPADDLE_JERK=$([int][math]::Round([double]$c.paddleAccelMs2 * 8000000)) -DPADDLE_GAIN_X10=$([int][math]::Round([double]$c.paddleGain * 10)) -DPOINT_RECENTER=$([int]$c.pointRecenter) -DPADDLE_MM=$([int]$c.paddleMm) -DSOUND_VOL_SMASH=$([int]$c.volSmash) -DSOUND_VOL_HOCKEY=$([int]$c.volHockey) -DSOUND_VOL_STRANGE=$([int]$c.volStrange) -DHOCKEY_SECONDS=$([int][math]::Round([double]$c.hockeyMin * 60)) -DHOCKEY_GOAL_MM=$([int]$c.hockeyGoalMm) -DRUNOUT_CLEAR_MM=$([int]$c.runoutClearMm) -DLED_SEC1=$([int]$c.ledSec1) -DLED_SEC2=$([int]$c.ledSec2) -DLED_SEC3=$([int]$c.ledSec3) -DLED_SEC4=$([int]$c.ledSec4) -DNUM_STRIP_LEDS=$([int]$c.ledSec1 + [int]$c.ledSec2 + [int]$c.ledSec3 + [int]$c.ledSec4) -DLED_SIDE1=$([int]$c.ledSide1) -DLED_SIDE2=$([int]$c.ledSide2) -DLED_SIDE3=$([int]$c.ledSide3) -DLED_SIDE4=$([int]$c.ledSide4) -DLED_REV1=$([int]$c.ledRev1) -DLED_REV2=$([int]$c.ledRev2) -DLED_REV3=$([int]$c.ledRev3) -DLED_REV4=$([int]$c.ledRev4) " +
  "-DBALL_SPEED_STEPS=$(([math]::Sqrt([double]$c.ballYSteps * [double]$c.ballYSteps + [double]$c.ballZSteps * [double]$c.ballZSteps)).ToString('0.00', $inv))f" + " " + (Get-LedFlags)
}
function Get-EspFlags { "-DAUDIO_MASTER_VOLUME=$($script:Cfg.audioMaster) -DAUDIO_CODEC_VOLUME=$($script:Cfg.audioCodec)" }

# ---------------- fenetre ----------------
$form = New-Object System.Windows.Forms.Form
$form.Text = 'Smash Makers Studio - Arcade Makers - 04/12/2026'
$form.Size = New-Object System.Drawing.Size(1090, 824)
$form.MinimumSize = New-Object System.Drawing.Size(900, 650)
$form.StartPosition = 'CenterScreen'
$form.Font = New-Object System.Drawing.Font('Segoe UI', 9)
# ---------------- theme sombre Arcade (lisible daltonien : chaque etat est ecrit en texte avec un symbole) ----------------
function Rgb($r, $g, $b) { [System.Drawing.Color]::FromArgb($r, $g, $b) }
$script:ClrBg = Rgb 24 26 31; $script:ClrCard = Rgb 34 37 44; $script:ClrInput = Rgb 44 48 56; $script:ClrBorder = Rgb 62 67 78
$script:ClrText = Rgb 232 234 237; $script:ClrText2 = Rgb 154 160 166
$script:ClrCyan = Rgb 0 229 255; $script:ClrMagenta = Rgb 255 42 133; $script:ClrStop = Rgb 179 38 30
$script:ClrOk = $script:ClrCyan; $script:ClrBad = $script:ClrMagenta; $script:ClrBusy = Rgb 255 193 7
$form.BackColor = $script:ClrBg; $form.ForeColor = $script:ClrText
function Set-TabStyle($tc) {
  $tc.DrawMode = 'OwnerDrawFixed'
  $tc.Padding = New-Object System.Drawing.Point(18, 8)
  $tc.Add_DrawItem({
    $tc2 = $this; $e = $_; $g = $e.Graphics
    $sel = ($e.Index -eq $tc2.SelectedIndex)
    $bb = New-Object System.Drawing.SolidBrush($script:ClrBg); $g.FillRectangle($bb, $e.Bounds); $bb.Dispose()
    $r = New-Object System.Drawing.Rectangle(($e.Bounds.X + 3), ($e.Bounds.Y + 3), ($e.Bounds.Width - 7), ($e.Bounds.Height - 6))
    if ($sel) {
      # onglet actif : pastille arrondie avec contour (la forme suffit, pas seulement la couleur)
      $g.SmoothingMode = 'AntiAlias'
      $p = [SmashUi.G]::Round($r, 8)
      $fb = New-Object System.Drawing.SolidBrush($script:ClrCard); $g.FillPath($fb, $p); $fb.Dispose()
      $pen = New-Object System.Drawing.Pen($script:ClrCyan, 1.5); $g.DrawPath($pen, $p); $pen.Dispose(); $p.Dispose()
    }
    $fc = if ($sel) { $script:ClrCyan } else { $script:ClrText2 }
    [System.Windows.Forms.TextRenderer]::DrawText($g, $tc2.TabPages[$e.Index].Text, $tc2.Font, $r, $fc, [System.Windows.Forms.TextFormatFlags]'HorizontalCenter, VerticalCenter, SingleLine')
  })
}
function Set-Theme($root) {
  foreach ($x in $root.Controls) {
    $n = $x.GetType().Name
    if ($n -eq 'Button') {
      if ($x.FlatStyle -eq 'Standard') { $x.FlatStyle = 'Flat'; $x.UseVisualStyleBackColor = $false; $x.BackColor = $script:ClrInput; $x.ForeColor = $script:ClrText; $x.FlatAppearance.BorderSize = 1; $x.FlatAppearance.BorderColor = $script:ClrBorder; $x.FlatAppearance.MouseOverBackColor = $script:ClrBorder; $x.FlatAppearance.MouseDownBackColor = $script:ClrCard }
    } elseif ($n -eq 'TabPage') { $x.UseVisualStyleBackColor = $false; $x.BackColor = $script:ClrBg; $x.ForeColor = $script:ClrText }
    elseif ($n -eq 'TextBox' -or $n -eq 'RichTextBox' -or $n -eq 'ListBox' -or $n -eq 'NumericUpDown' -or $n -eq 'ComboBox') {
      if ($x.BackColor.ToArgb() -eq [System.Drawing.Color]::Black.ToArgb()) { $x.BackColor = Rgb 16 18 22 } else { $x.BackColor = $script:ClrInput; $x.ForeColor = $script:ClrText }
      if ($n -eq 'ComboBox') { $x.FlatStyle = 'Flat' }
      if ($n -eq 'TextBox' -or $n -eq 'NumericUpDown' -or $n -eq 'ListBox') { $x.BorderStyle = 'FixedSingle' }
    } elseif ($n -eq 'TrackBar') { $x.BackColor = $script:ClrBg }
    if ($n -ne 'NumericUpDown' -and $x.Controls.Count -gt 0) { Set-Theme $x }
  }
}


# ---------------- en-tete : logo Arcade Makers + date de creation ----------------
$script:CreationDate = '04/12/2026'
$hdr = New-Object System.Windows.Forms.Panel
$hdr.Location = '0,0'; $hdr.Size = '1090,68'; $hdr.BackColor = $script:ClrCard; $hdr.Anchor = 'Top,Left,Right'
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

Set-TabStyle $tabs
$tabs.Font = New-Object System.Drawing.Font('Segoe UI', 11)
function New-MainPage($title) { $p = New-Object System.Windows.Forms.TabPage; $p.Text = $title; $p.Font = $form.Font; $p.UseVisualStyleBackColor = $false; $p.BackColor = $script:ClrBg; $tabs.TabPages.Add($p); $p }
function New-SubTabs($page) { $tc = New-Object System.Windows.Forms.TabControl; $tc.Dock = 'Fill'; $tc.Font = New-Object System.Drawing.Font('Segoe UI', 10); Set-TabStyle $tc; $page.Controls.Add($tc); $tc }
$pgDash = New-MainPage ((T 'tab_dash'))
$pgMeca = New-MainPage ((T 'tab_meca')); $subMeca = New-SubTabs $pgMeca
$pgLedSnd = New-MainPage ((T 'tab_ledsound')); $subLed = New-SubTabs $pgLedSnd
$pgDiag = New-MainPage ((T 'tab_diag')); $subDiag = New-SubTabs $pgDiag
function New-Tab($title, $tc) { $t = New-Object System.Windows.Forms.TabPage; $t.Text = $title; $t.AutoScroll = $true; $t.Font = $form.Font; $t.UseVisualStyleBackColor = $false; $t.BackColor = $script:ClrBg; $tc.TabPages.Add($t); $t }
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
  $b = New-Object SmashUi.RoundButton; $b.Radius = 7; $b.BackColor = $script:ClrInput; $b.ForeColor = $script:ClrText; $b.Text = $text; $b.Location = New-Object System.Drawing.Point($x, $y)
  $b.Size = New-Object System.Drawing.Size($w, $h); $b.Add_Click($handler); $parent.Controls.Add($b); [void]$script:Btns.Add($b); $b
}

Load-Cfg

# ---------------- onglet Reglages SKR ----------------
$tR = New-Tab (T 'tab_settings') $subMeca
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
$lw.ForeColor = $script:ClrBad

New-Label $tR (T 'sec_safety') 10 300 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_servemargin') 10 324 330 | Out-Null
$nServeMargin = New-Num $tR 345 322 0 50 1 $script:Cfg.serveMarginMm
New-Label $tR (T 'lbl_servemarginwarn') 10 350 900 | Out-Null

New-Label $tR (T 'lbl_edgemargin') 10 378 330 | Out-Null
# Doit rester sous la ligne de rebond (10 mm) : a 10 mm ou plus, un point marque coupait la carte.
$nEdgeMargin = New-Num $tR 345 376 0 9 1 $script:Cfg.edgeMarginMm
New-Label $tR (T 'lbl_edgemarginwarn') 10 404 900 | Out-Null
$lew = New-Label $tR (T 'lbl_edgemarginwarn2') 10 424 900
$lew.ForeColor = $script:ClrBad

# Recul de la ligne de frappe par cote (mm) : la balle s'arrete plus tot devant la raquette si elle la touche.
New-Label $tR (T 'lbl_reboundj1') 10 456 330 | Out-Null
$nRebJ1 = New-Num $tR 345 454 0 30 1 $script:Cfg.reboundExtraJ1mm
New-Label $tR (T 'lbl_reboundj2') 450 456 200 | Out-Null
$nRebJ2 = New-Num $tR 655 454 0 30 1 $script:Cfg.reboundExtraJ2mm

New-Label $tR (T 'sec_zcurrent') 10 488 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_zcurrent') 10 512 330 | Out-Null
$nZCurrent = New-Num $tR 345 510 600 2000 0 $script:Cfg.gameCurrentZma
New-Label $tR (T 'lbl_zcurrentwarn') 10 538 900 | Out-Null
New-Label $tR (T 'lbl_xcurrent') 10 570 330 | Out-Null
$nXCurrent = New-Num $tR 345 568 200 2000 0 $script:Cfg.gameCurrentXma
New-Label $tR (T 'lbl_e0current') 450 570 200 | Out-Null
$nE0Current = New-Num $tR 655 568 200 2000 0 $script:Cfg.gameCurrentE0ma
New-Label $tR (T 'lbl_ycurrent') 10 596 330 | Out-Null
$nYCurrent = New-Num $tR 345 594 200 2000 0 $script:Cfg.gameCurrentYma
$cForceSpreadCycle = New-Chk $tR (T 'chk_forcespreadcycle') 10 622 900 ($script:Cfg.forceZSpreadCycle -eq 1)
$cForceSpreadCycle.ForeColor = $script:ClrBad
New-Label $tR (T 'lbl_forcespreadcyclewarn') 10 646 900 | Out-Null

New-Label $tR (T 'sec_match') 10 680 300 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_points') 10 704 330 | Out-Null
$nTarget = New-Num $tR 345 702 3 30 0 $script:Cfg.matchTarget
New-Label $tR (T 'lbl_sets') 450 704 200 | Out-Null
$nSets = New-Num $tR 655 702 1 5 0 $script:Cfg.setsToWin

New-Label $tR (T 'sec_gamespeeds') 10 736 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_ballysteps') 10 760 330 | Out-Null
$nBallY = New-Num $tR 345 758 1000 50000 0 $script:Cfg.ballYSteps
New-Label $tR (T 'lbl_ballzsteps') 450 760 200 | Out-Null
# Z en 1/8 + SpreadCycle permanent en jeu : jusqu'a 50000 pas/s (monter par paliers : demi-tours secs a chaque rebond).
$nBallZ = New-Num $tR 655 758 1000 50000 0 $script:Cfg.ballZSteps
New-Label $tR (T 'lbl_paddlesteps') 10 792 330 | Out-Null
# Raquettes et balle en 1/8 + SpreadCycle en jeu (firmware) : jusqu'a 50000 pas/s comptes en 1/16 (62,5 cm/s), comptage direct 1/8 a 26 kHz.
$nPaddleSteps = New-Num $tR 345 790 1000 50000 0 $script:Cfg.paddleSteps
# Acceleration de la balle (Y et Z) : rebonds arrondis, valide au banc a 5 m/s2 (onglet Test rebonds).
New-Label $tR (T 'lbl_ballaccel') 450 792 200 | Out-Null
$nBallAccel = New-Num $tR 655 790 0.25 10 2 $script:Cfg.ballAccelMs2
New-Label $tR (T 'lbl_gamespeedsnote') 10 822 900 36 | Out-Null
# Seuil de contact StallGuard par axe (prises d'origine et tests de vitesse).
New-Label $tR (T 'sec_sgcontact') 10 852 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_sgpctx') 10 878 330 | Out-Null
$nSgPctX = New-Num $tR 345 876 60 92 0 $script:Cfg.sgPctX
New-Label $tR (T 'lbl_sgpcte0') 450 878 200 | Out-Null
$nSgPctE0 = New-Num $tR 655 876 60 92 0 $script:Cfg.sgPctE0
New-Label $tR (T 'lbl_sgpcty') 10 904 330 | Out-Null
$nSgPctY = New-Num $tR 345 902 60 92 0 $script:Cfg.sgPctY
New-Label $tR (T 'lbl_sgpctz') 450 904 200 | Out-Null
$nSgPctZ = New-Num $tR 655 902 60 92 0 $script:Cfg.sgPctZ
New-Label $tR (T 'lbl_sgpctnote') 10 932 900 52 | Out-Null
# Le contenu de cet onglet depasse la hauteur visible de la zone d'onglets : forcer la barre de
# defilement verticale (AutoScroll seul ne la fait pas toujours apparaitre de façon fiable).
New-Label $tR (T 'sec_ailevel') 10 996 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_ailevel') 10 1022 330 | Out-Null
$cmbAiLevel = New-Object System.Windows.Forms.ComboBox
$cmbAiLevel.Location = New-Object System.Drawing.Point(345, 1019); $cmbAiLevel.Size = New-Object System.Drawing.Size(300, 22)
$cmbAiLevel.DropDownStyle = 'DropDownList'
foreach ($k in @('ai_level1', 'ai_level2', 'ai_level3')) { [void]$cmbAiLevel.Items.Add((T $k)) }
$cmbAiLevel.SelectedIndex = [math]::Min(2, [math]::Max(0, [int]$script:Cfg.aiLevel - 1))
$tR.Controls.Add($cmbAiLevel)
New-Label $tR (T 'lbl_ailevelnote') 10 1050 900 36 | Out-Null
New-Label $tR (T 'sec_ballreturn') 10 1096 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_ballreturnspeed') 10 1122 330 | Out-Null
$nBallReturnSpeed = New-Num $tR 345 1120 10 60 0 $script:Cfg.ballReturnCms
New-Label $tR (T 'lbl_ballreturnaccel') 450 1122 200 | Out-Null
$nBallReturnAccel = New-Num $tR 655 1120 1 7.5 1 $script:Cfg.ballReturnAccel
New-Label $tR (T 'lbl_ballreturnnote') 10 1150 900 36 | Out-Null
New-Label $tR (T 'sec_paddles') 10 1196 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tR (T 'lbl_paddleaccel') 10 1222 330 | Out-Null
$nPaddleAccel = New-Num $tR 345 1220 0.5 7.5 2 $script:Cfg.paddleAccelMs2
New-Label $tR (T 'lbl_paddlegain') 450 1222 200 | Out-Null
$nPaddleGain = New-Num $tR 655 1220 6 15 1 $script:Cfg.paddleGain
$cPointRecenter = New-Chk $tR (T 'chk_pointrecenter') 10 1250 600 ([int]$script:Cfg.pointRecenter -eq 1)
New-Label $tR (T 'lbl_paddlenote') 10 1278 900 36 | Out-Null
New-Label $tR (T 'lbl_paddlemm') 10 1318 330 | Out-Null
$nPaddleMm = New-Num $tR 345 1316 30 100 0 $script:Cfg.paddleMm
New-Label $tR (T 'lbl_smashgoal') 10 1352 330 | Out-Null
$nSmashGoal = New-Num $tR 345 1350 0 400 0 $script:Cfg.hockeyGoalMm
New-Label $tR (T 'lbl_hockeymin') 10 1386 330 | Out-Null
$nHockeyMin = New-Num $tR 345 1384 1 15 1 $script:Cfg.hockeyMin
New-Label $tR (T 'lbl_runoutclear') 10 1420 330 | Out-Null
$nRunoutClear = New-Num $tR 345 1418 0 40 0 $script:Cfg.runoutClearMm
$tR.AutoScrollMinSize = New-Object System.Drawing.Size(0, 1470)

# ---------------- onglet Son ESP32 ----------------
$tS = New-Tab (T 'tab_sound') $subLed
New-Label $tS (T 'lbl_vol') 10 20 330 | Out-Null
$nAudM = New-Num $tS 345 18 0 100 0 $script:Cfg.audioMaster
New-Label $tS (T 'lbl_codec') 10 52 330 | Out-Null
$nAudC = New-Num $tS 345 50 0 100 0 $script:Cfg.audioCodec
New-Label $tS (T 'lbl_soundnote') 10 90 900 | Out-Null
New-Label $tS (T 'sec_gamevol') 10 180 400 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tS (T 'lbl_volsmash') 10 206 330 | Out-Null
$nVolSmash = New-Num $tS 345 204 0 100 0 $script:Cfg.volSmash
New-Label $tS (T 'lbl_volhockey') 10 236 330 | Out-Null
$nVolHockey = New-Num $tS 345 234 0 100 0 $script:Cfg.volHockey
New-Label $tS (T 'lbl_volstrange') 10 266 330 | Out-Null
$nVolStrange = New-Num $tS 345 264 0 100 0 $script:Cfg.volStrange
New-Label $tS (T 'lbl_gamevolnote') 10 298 900 54 | Out-Null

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
  $c.reboundExtraJ1mm = [double]$nRebJ1.Value; $c.reboundExtraJ2mm = [double]$nRebJ2.Value
  $c.gameCurrentZma = [int]$nZCurrent.Value
  $c.gameCurrentXma = [int]$nXCurrent.Value; $c.gameCurrentYma = [int]$nYCurrent.Value; $c.gameCurrentE0ma = [int]$nE0Current.Value
  $c.forceZSpreadCycle = [int]$cForceSpreadCycle.Checked
  $c.sgPctX = [int]$nSgPctX.Value; $c.sgPctY = [int]$nSgPctY.Value; $c.sgPctZ = [int]$nSgPctZ.Value; $c.sgPctE0 = [int]$nSgPctE0.Value
  $c.matchTarget = [int]$nTarget.Value; $c.setsToWin = [int]$nSets.Value
  $c.aiLevel = [int]$cmbAiLevel.SelectedIndex + 1
  $c.ballReturnCms = [double]$nBallReturnSpeed.Value; $c.ballReturnAccel = [double]$nBallReturnAccel.Value
  $c.paddleAccelMs2 = [double]$nPaddleAccel.Value; $c.paddleGain = [double]$nPaddleGain.Value; $c.pointRecenter = [int]$cPointRecenter.Checked; $c.paddleMm = [int]$nPaddleMm.Value
  $c.hockeyGoalMm = [int]$nSmashGoal.Value; $c.runoutClearMm = [int]$nRunoutClear.Value; $c.ledSec1 = [int]$nLedSec1.Value; $c.ledSec2 = [int]$nLedSec2.Value; $c.ledSec3 = [int]$nLedSec3.Value; $c.ledSec4 = [int]$nLedSec4.Value; if ($script:cmbLedSide) { for ($i = 1; $i -le 4; $i++) { $c["ledSide$i"] = [int]$script:cmbLedSide[$i - 1].SelectedIndex; $c["ledRev$i"] = [int]$script:chkLedRev[$i - 1].Checked } }; $c.hockeyMin = [double]$nHockeyMin.Value
  $c.volSmash = [int]$nVolSmash.Value; $c.volHockey = [int]$nVolHockey.Value; $c.volStrange = [int]$nVolStrange.Value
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
  else { Start-Process notepad.exe -ArgumentList ('"{0}"' -f $file); $lblStatus.Text = (T 'notepad_open' $line); $lblStatus.ForeColor = $script:ClrBusy }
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
  $lblStatus.Text = (T 'status_report'); $lblStatus.ForeColor = $script:ClrOk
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
  try { Copy-Item $script:LastBin (Join-Path "$drive\" 'firmware.bin') -Force; $lblStatus.Text = (T 'status_copied' $drive); $lblStatus.ForeColor = $script:ClrOk }
  catch { $lblStatus.Text = (T 'status_copyfail' $_.Exception.Message); $lblStatus.ForeColor = $script:ClrBad }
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
    $lblStatus.Text = (T 'status_espcopied' $drive); $lblStatus.ForeColor = $script:ClrOk
  } catch { $lblStatus.Text = (T 'status_copyfail' $_.Exception.Message); $lblStatus.ForeColor = $script:ClrBad }
}
$btnSdRefresh = New-Btn $form (T 'btn_refresh') 290 657 70 28 { Refresh-Sd }
$btnCopy = New-Btn $form (T 'btn_copysd') 365 657 215 28 { Do-CopySd }
$btnSdOutdir = New-Btn $form (T 'btn_outdir') 585 657 105 28 { Start-Process explorer.exe $script:OutDir }
$btnSdInstall = New-Btn $form (T 'btn_install') 695 657 135 28 { Install-Pio }
$btnSdEject = New-Btn $form (T 'btn_eject') 840 657 110 28 { Eject-Sd }
foreach ($bSd in @($btnSdRefresh,$btnCopy,$btnSdOutdir,$btnSdInstall,$btnSdEject)) { $bSd.Anchor = 'Bottom,Left' }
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
  $lblStatus.ForeColor = $script:ClrBusy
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
      $lblStatus.ForeColor = $script:ClrOk
    } else { throw (T 'err_notfound') }
  } catch {
    $lblStatus.Text = (T 'inst_fail' $_.Exception.Message)
    $lblStatus.ForeColor = $script:ClrBad
    $txtLog.AppendText("`r`n" + (T 'inst_failhint' $_.Exception.Message).Replace("`n","`r`n") + "`r`n")
  }
  Set-Busy $false
}

# ---------------- moteur de compilation ----------------
function Set-Busy([bool]$busy) {
  foreach ($b in $script:Btns) { $b.Enabled = -not $busy }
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
  $lblStatus.Text = (T 'status_building' $envName); $lblStatus.ForeColor = $script:ClrBusy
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
      $lblStatus.Text = (T 'status_ejected' $drive); $lblStatus.ForeColor = $script:ClrOk
      Refresh-Sd
    } else {
      $lblStatus.Text = (T 'status_ejectfail' (T 'msg_nosd')); $lblStatus.ForeColor = $script:ClrBad
    }
  } catch {
    $lblStatus.Text = (T 'status_ejectfail' $_.Exception.Message); $lblStatus.ForeColor = $script:ClrBad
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
    $lblStatus.Text = (T 'status_autocopied' $drive); $lblStatus.ForeColor = $script:ClrOk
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
    $lblStatus.Text = (T 'status_uploaded'); $lblStatus.ForeColor = $script:ClrOk
  } elseif ($ok) {
    $src = Join-Path $script:BuildDir ".pio\build\$($script:BuildEnv)\firmware.bin"
    if (Test-Path $src) {
      $dst = Join-Path $script:OutDir ('{0}_{1}.bin' -f $script:OutName, (Get-Date -Format 'yyyyMMdd_HHmmss'))
      Copy-Item $src $dst -Force
      if ($script:OutName -like 'ESP32*') { $script:LastEspBin = $dst } else { $script:LastBin = $dst }
      $txtLog.AppendText("`r`n" + (T 'log_ok' @($dst, (Get-Item $dst).Length)) + "`r`n")
      $lblStatus.Text = (T $(if ($script:OutName -like 'ESP32*') { 'status_okesp' } else { 'status_ok' }) ([IO.Path]::GetFileName($dst)))
      $lblStatus.ForeColor = $script:ClrOk
      Try-AutoCopySd $dst ($script:OutName -like 'ESP32*')
    } else { $lblStatus.Text = (T 'status_nobin'); $lblStatus.ForeColor = $script:ClrBad }
  } else {
    $txtLog.AppendText("`r`n" + (T 'log_fail' $script:Proc.ExitCode) + "`r`n")
    $lblStatus.Text = (T 'status_fail'); $lblStatus.ForeColor = $script:ClrBad
  }
  Set-Busy $false
}
$timer = New-Object System.Windows.Forms.Timer
$timer.Interval = 600
$timer.Add_Tick({
  Read-LogTail
  if ($script:Proc.HasExited) { $timer.Stop(); Finish-Build }
})

# ---------------- liaison serie avec la carte (utilisee par la calibration des codeurs) ----------------
function Refresh-PortCombo($combo) {
  if (-not $combo) { return }
  $cur = $combo.SelectedItem
  $combo.Items.Clear()
  foreach ($p in ([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object)) { [void]$combo.Items.Add($p) }
  if ($cur -and $combo.Items.Contains($cur)) { $combo.SelectedItem = $cur }
  elseif ($combo.Items.Count -gt 0) { $combo.SelectedIndex = 0 }
}
function Refresh-SkrPorts { Refresh-PortCombo $script:cmbPortD; Refresh-PortCombo $script:cmbPortC; Refresh-PortCombo $script:cmbPortM }
function Close-SkrPort { if ($script:SkrPort) { try { if ($script:SkrPort.IsOpen) { $script:SkrPort.Close() } } catch {}; $script:SkrPort = $null } }
function Open-SkrPort([string]$portName) {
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

# ---------------- onglet Couleurs LED (bande NeoPixel, reglages par jeu, compiles dans le firmware SKR) ----------------
$tL = New-Tab (T 'tab_led') $subLed
New-Label $tL (T 'sec_led') 10 8 900 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tL (T 'lbl_ledhint') 10 28 960 34 | Out-Null
function Hex-ToColor([string]$h) {
  $h = ($h -replace '[^0-9A-Fa-f]', '').PadLeft(6, '0')
  [System.Drawing.Color]::FromArgb(255, [Convert]::ToInt32($h.Substring(0, 2), 16), [Convert]::ToInt32($h.Substring(2, 2), 16), [Convert]::ToInt32($h.Substring(4, 2), 16))
}
function Set-LedColorButton($b, [string]$hex) {
  $c = Hex-ToColor $hex
  $b.BackColor = $c; $b.Text = '#' + $hex.ToUpper()
  $b.ForeColor = if (($c.R * 299 + $c.G * 587 + $c.B * 114) / 1000 -gt 140) { [System.Drawing.Color]::Black } else { [System.Drawing.Color]::White }
}
$script:LedCtl = @(@{}, @{}, @{})
$ledGames = @('Smash Makers', 'Smash Hockey', 'Strange Makers')
$ledRows = @(
  @('bgMode', 'lbl_ledbgmode', 'combo', @('led_bg0', 'led_bg1', 'led_bg2', 'led_bg3', 'led_bg4', 'led_bg5')),
  @('bg', 'lbl_ledbg', 'color', $null),
  @('j1', 'lbl_ledj1', 'color', $null),
  @('j2', 'lbl_ledj2', 'color', $null),
  @('wall', 'lbl_ledwall', 'color', $null),
  @('hitMode', 'lbl_ledhitmode', 'combo', @('led_hit0', 'led_hit1', 'led_hit2', 'led_hit3')),
  @('hitMs', 'lbl_ledhitms', 'num', @(50, 2000)),
  @('pointMode', 'lbl_ledpoint', 'combo', @('led_point0', 'led_point1', 'led_point2')),
  @('level', 'lbl_ledlevel', 'num', @(5, 100))
)
$ledColX = @(250, 480, 710)
for ($g = 0; $g -lt 3; $g++) {
  New-Label $tL $ledGames[$g] $ledColX[$g] 70 210 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
}
# Choix d'une couleur : couleurs toutes pretes pour la bande LED (pas de noir : une LED noire est eteinte), ou couleur libre.
$script:LedPresets = @(@('led_c_white','FFFFFF'), @('led_c_red','FF0000'), @('led_c_orange','FF6000'), @('led_c_yellow','FFC000'), @('led_c_green','00FF00'),
  @('led_c_cyan','00FFFF'), @('led_c_blue','0000FF'), @('led_c_purple','8000FF'), @('led_c_pink','FF0080'))
function Set-LedColor($btn, [string]$hex) {
  $c = Hex-ToColor $hex
  if ($c.R -lt 16 -and $c.G -lt 16 -and $c.B -lt 16) {   # noir = LED eteinte : remplace par du blanc
    [System.Windows.Forms.MessageBox]::Show((T 'msg_ledblack'), 'Smash Makers Studio') | Out-Null; $hex = 'FFFFFF'
  }
  $script:Cfg["led$($btn.Tag[0])_$($btn.Tag[1])"] = $hex.ToUpper(); Save-Cfg; Set-LedColorButton $btn $hex
}
$ledColorClick = {
  $btn = $this
  $menu = New-Object System.Windows.Forms.ContextMenuStrip
  foreach ($pc in $script:LedPresets) {
    $it = New-Object System.Windows.Forms.ToolStripMenuItem((T $pc[0]))
    $it.Image = New-Object System.Drawing.Bitmap(16, 16); $gr = [System.Drawing.Graphics]::FromImage($it.Image); $gr.Clear((Hex-ToColor $pc[1])); $gr.DrawRectangle([System.Drawing.Pens]::Gray, 0, 0, 15, 15); $gr.Dispose()
    $it.Tag = @($btn, $pc[1]); $it.Add_Click({ Set-LedColor $this.Tag[0] $this.Tag[1] }); [void]$menu.Items.Add($it)
  }
  [void]$menu.Items.Add((New-Object System.Windows.Forms.ToolStripSeparator))
  $other = New-Object System.Windows.Forms.ToolStripMenuItem((T 'led_c_other')); $other.Tag = $btn
  $other.Add_Click({
    $b = $this.Tag; $dlg = New-Object System.Windows.Forms.ColorDialog
    $dlg.FullOpen = $true; $dlg.Color = Hex-ToColor ([string]$script:Cfg["led$($b.Tag[0])_$($b.Tag[1])"])
    if ($dlg.ShowDialog() -eq 'OK') { Set-LedColor $b ('{0:X2}{1:X2}{2:X2}' -f $dlg.Color.R, $dlg.Color.G, $dlg.Color.B) }
  })
  [void]$menu.Items.Add($other)
  $menu.Show($btn, (New-Object System.Drawing.Point(0, $btn.Height)))
}
$ledComboChange = { $script:Cfg["led$($this.Tag[0])_$($this.Tag[1])"] = $this.SelectedIndex; Save-Cfg }
$ledNumChange = { $script:Cfg["led$($this.Tag[0])_$($this.Tag[1])"] = [int]$this.Value; Save-Cfg }
$y = 96
foreach ($row in $ledRows) {
  $k = $row[0]
  New-Label $tL (T $row[1]) 10 ($y + 3) 235 | Out-Null
  for ($g = 0; $g -lt 3; $g++) {
    $x = $ledColX[$g]; $val = $script:Cfg["led$($g)_$k"]
    switch ($row[2]) {
      'combo' {
        $cb = New-Object System.Windows.Forms.ComboBox; $cb.DropDownStyle = 'DropDownList'
        $cb.Location = New-Object System.Drawing.Point($x, $y); $cb.Size = New-Object System.Drawing.Size(210, 22)
        foreach ($o in $row[3]) { [void]$cb.Items.Add((T $o)) }
        $cb.SelectedIndex = [math]::Min([math]::Max([int]$val, 0), $row[3].Count - 1)
        $cb.Tag = @($g, $k); $cb.Add_SelectedIndexChanged($ledComboChange); $tL.Controls.Add($cb); $ctl = $cb
      }
      'color' {
        $b = New-Btn $tL '' $x ($y - 1) 210 26 $ledColorClick; $b.Tag = @($g, $k); $b.FlatStyle = 'Flat'
        Set-LedColorButton $b ([string]$val); $ctl = $b
      }
      'num' {
        $n = New-Num $tL $x $y $row[3][0] $row[3][1] 0 $val; $n.Tag = @($g, $k); $n.Add_ValueChanged($ledNumChange); $ctl = $n
      }
    }
    $script:LedCtl[$g][$k] = $ctl
  }
  $y += 32
}
function Reset-LedDefaults {
  for ($g = 0; $g -lt 3; $g++) {
    foreach ($row in $ledRows) {
      $k = $row[0]; $v = $script:LedDefaults[$g][$k]; $script:Cfg["led$($g)_$k"] = $v; $ctl = $script:LedCtl[$g][$k]
      switch ($row[2]) { 'combo' { $ctl.SelectedIndex = [int]$v } 'color' { Set-LedColorButton $ctl ([string]$v) } 'num' { $ctl.Value = [int]$v } }
    }
  }
  Save-Cfg
}
New-Btn $tL (T 'btn_leddefaults') 10 ($y + 8) 230 30 { Reset-LedDefaults } | Out-Null
New-Label $tL (T 'lbl_lednote') 250 ($y + 10) 670 40 | Out-Null
# ---- Essai des 4 bandeaux (commande LEDTEST, table dans le menu service, entree LED) ----
$ly = $y + 60
New-Label $tL (T 'sec_ledtest') 10 $ly 900 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tL (T 'lbl_ledtesthint') 10 ($ly + 20) 960 34 | Out-Null
$nLedSec = @()
for ($i = 1; $i -le 4; $i++) {
  New-Label $tL ((T 'lbl_ledsec') -f $i) (10 + ($i - 1) * 230) ($ly + 62) 120 | Out-Null
  $nLedSec += New-Num $tL (130 + ($i - 1) * 230) ($ly + 60) 1 500 0 $script:Cfg["ledSec$i"]
}
$nLedSec1 = $nLedSec[0]; $nLedSec2 = $nLedSec[1]; $nLedSec3 = $nLedSec[2]; $nLedSec4 = $nLedSec[3]
$lblLedTotal = New-Label $tL '' 10 ($ly + 90) 900
function Update-LedTotal { $lblLedTotal.Text = (T 'lbl_ledtotal') -f ([int]$nLedSec1.Value + [int]$nLedSec2.Value + [int]$nLedSec3.Value + [int]$nLedSec4.Value) }
foreach ($n in $nLedSec) { $n.Add_ValueChanged({ Update-LedTotal }) }
Update-LedTotal
New-Label $tL (T 'lbl_measureport') 10 ($ly + 122) 100 | Out-Null
$script:cmbPortL = New-Object System.Windows.Forms.ComboBox
$script:cmbPortL.Location = New-Object System.Drawing.Point(115, ($ly + 119)); $script:cmbPortL.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortL.DropDownStyle = 'DropDownList'; $tL.Controls.Add($script:cmbPortL)
New-Btn $tL (T 'btn_refreshport') 265 ($ly + 118) 150 24 { Refresh-PortCombo $script:cmbPortL } | Out-Null
# Choix du port par l'utilisateur : PAUSE tout de suite et toutes les LED eteintes, pret pour les essais.
$script:cmbPortL.Add_SelectionChangeCommitted({
  $pn = [string]$script:cmbPortL.SelectedItem; if (-not $pn) { return }
  $sp = Open-SkrPort $pn; if (-not $sp) { return }
  try { $sp.DiscardInBuffer(); $sp.WriteLine('PAUSE'); Start-Sleep -Milliseconds 300; $sp.WriteLine('LEDTEST 0 000000') } catch { $lblLedTestStatus.Text = (T 'ledtest_fail'); return }
  $txtLog.AppendText("> PAUSE`r`n> LEDTEST 0 000000`r`n"); $lblLedTestStatus.Text = (T 'ledtest_dark')
})
$lblLedTestStatus = New-Label $tL (T 'ledtest_idle') 10 ($ly + 190) 600
New-Label $tL (T 'lbl_ledtestlevel') 620 ($ly + 190) 170 | Out-Null
$nLedLevel = New-Num $tL 795 ($ly + 187) 1 100 0 $script:Cfg.ledTestLevel
$nLedLevel.Add_ValueChanged({ $script:Cfg.ledTestLevel = [int]$nLedLevel.Value; if ($script:SkrPort -and $script:SkrPort.IsOpen) { try { $script:SkrPort.WriteLine('LEDLEVEL ' + [int]$nLedLevel.Value) } catch {} } })
function Send-LedTest([string]$what) {
  Read-UiToCfg
  $portName = if ($script:cmbPortL.SelectedItem) { [string]$script:cmbPortL.SelectedItem } else { $null }
  $sp = Open-SkrPort $portName
  if (-not $sp) { return }
  $cmd = if ($what -eq 'OFF') { 'LEDTEST OFF' } elseif ($what -like 'GAME *') { 'LED' + $what } else { 'LEDTEST {0} FFFFFF' -f $what }
  $txtLog.AppendText('> ' + $cmd + "`r`n")
  try { $sp.ReadTimeout = 100; $sp.DiscardInBuffer(); if ($what -ne 'OFF') { $sp.WriteLine('LEDLEVEL ' + [int]$nLedLevel.Value) }; $sp.WriteLine($cmd) } catch { $lblLedTestStatus.Text = (T 'ledtest_fail'); return }
  $deadline = (Get-Date).AddMilliseconds(1000)
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r"); $txtLog.AppendText($line + "`r`n")
    if ($line -like 'LEDTEST*') { $lblLedTestStatus.Text = $line; return }
  }
  $lblLedTestStatus.Text = (T 'ledtest_noreply')
}
New-Btn $tL (T 'btn_ledtestall') 10 ($ly + 152) 150 30 { Send-LedTest '0' } | Out-Null
for ($i = 1; $i -le 4; $i++) {
  $b = New-Btn $tL ((T 'btn_ledtestsec') -f $i) (170 + ($i - 1) * 140) ($ly + 152) 130 30 { Send-LedTest ([string]$this.Tag) }
  $b.Tag = $i
}
New-Btn $tL (T 'btn_ledtestoff') 730 ($ly + 152) 150 30 { Send-LedTest 'OFF' } | Out-Null
# Effets reels du jeu (couleurs compilees : recompiler le jeu SKR apres un changement de couleur)
New-Label $tL (T 'lbl_ledgame') 10 ($ly + 222) 120 | Out-Null
$cmbLedGame = New-Object System.Windows.Forms.ComboBox; $cmbLedGame.DropDownStyle = 'DropDownList'
$cmbLedGame.Location = New-Object System.Drawing.Point(130, ($ly + 219)); $cmbLedGame.Size = New-Object System.Drawing.Size(120, 22)
foreach ($k in @('SMASH', 'HOCKEY', 'STRANGE')) { [void]$cmbLedGame.Items.Add($k) }; $cmbLedGame.SelectedIndex = 0; $tL.Controls.Add($cmbLedGame)
$cmbLedScene = New-Object System.Windows.Forms.ComboBox; $cmbLedScene.DropDownStyle = 'DropDownList'
$cmbLedScene.Location = New-Object System.Drawing.Point(260, ($ly + 219)); $cmbLedScene.Size = New-Object System.Drawing.Size(170, 22)
foreach ($k in @('ledg_bg', 'ledg_hit1', 'ledg_hit2', 'ledg_wall', 'ledg_point1', 'ledg_point2', 'ledg_win')) { [void]$cmbLedScene.Items.Add((T $k)) }; $cmbLedScene.SelectedIndex = 1; $tL.Controls.Add($cmbLedScene)
$cmbLedSec = New-Object System.Windows.Forms.ComboBox; $cmbLedSec.DropDownStyle = 'DropDownList'
$cmbLedSec.Location = New-Object System.Drawing.Point(440, ($ly + 219)); $cmbLedSec.Size = New-Object System.Drawing.Size(140, 22)
[void]$cmbLedSec.Items.Add((T 'btn_ledtestall')); for ($i = 1; $i -le 4; $i++) { [void]$cmbLedSec.Items.Add(((T 'btn_ledtestsec') -f $i)) }; $cmbLedSec.SelectedIndex = 0; $tL.Controls.Add($cmbLedSec)
New-Btn $tL (T 'btn_ledgameplay') 590 ($ly + 217) 180 28 { Send-LedTest ('GAME {0} {1} {2}' -f $cmbLedSec.SelectedIndex, $cmbLedGame.SelectedIndex, $cmbLedScene.SelectedIndex) } | Out-Null
New-Label $tL (T 'lbl_ledgamenote') 10 ($ly + 252) 960 20 | Out-Null
# Cote de la table ou est pose chaque bandeau (pour placer frappes et rebonds au bon endroit)
New-Label $tL (T 'lbl_ledlayout') 10 ($ly + 280) 960 34 | Out-Null
$script:cmbLedSide = @(); $script:chkLedRev = @()
for ($i = 1; $i -le 4; $i++) {
  $x0 = 10 + ($i - 1) * 230
  New-Label $tL ((T 'lbl_ledsec') -f $i).Split(':')[0] $x0 ($ly + 320) 70 | Out-Null
  $cb = New-Object System.Windows.Forms.ComboBox; $cb.DropDownStyle = 'DropDownList'
  $cb.Location = New-Object System.Drawing.Point(($x0 + 70), ($ly + 317)); $cb.Size = New-Object System.Drawing.Size(140, 22)
  foreach ($k in @('led_side0', 'led_side1', 'led_side2', 'led_side3')) { [void]$cb.Items.Add((T $k)) }
  $cb.SelectedIndex = [int]$script:Cfg["ledSide$i"]; $tL.Controls.Add($cb); $script:cmbLedSide += $cb
  $ck = New-Object System.Windows.Forms.CheckBox; $ck.Text = (T 'chk_ledrev'); $ck.AutoSize = $true
  $ck.Location = New-Object System.Drawing.Point(($x0 + 70), ($ly + 345)); $ck.Checked = ([int]$script:Cfg["ledRev$i"] -ne 0); $tL.Controls.Add($ck); $script:chkLedRev += $ck
}
# Flashs d'impact, reglages communs aux 3 jeux : envoyes tout de suite a la carte (SET LBG/LFL/LFW, jeu en PAUSE),
# enregistres dans studio_reglages.json et compiles dans le jeu SKR (LED_BG_PCT, LED_FLASH_PCT, LED_FLASH_W).
New-Label $tL (T 'sec_ledfx') 10 ($ly + 385) 600 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
$script:LedFxRows = @(@('ledBgPct', 'LBG', 'lbl_ledbgpct', 0, 50, '%'), @('ledFlashPct', 'LFL', 'lbl_ledflashpct', 10, 100, '%'), @('ledFlashW', 'LFW', 'lbl_ledflashw', 1, 150, 'LED'))
$script:LedFxVal = @{}
function Send-LedFx([string]$name, [int]$v) {
  if ($script:SkrPort -and $script:SkrPort.IsOpen) { try { $script:SkrPort.WriteLine(('SET {0} {1}' -f $name, $v)) } catch {} }
}
$fy = $ly + 410
foreach ($fr in $script:LedFxRows) {
  New-Label $tL (T $fr[2]) 10 $fy 300 | Out-Null
  $tb = New-Object System.Windows.Forms.TrackBar
  $tb.Location = New-Object System.Drawing.Point(315, ($fy - 4)); $tb.Size = New-Object System.Drawing.Size(420, 30)
  $tb.Minimum = $fr[3]; $tb.Maximum = $fr[4]; $tb.TickStyle = 'None'; $tb.SmallChange = 1; $tb.LargeChange = 5
  $tb.Value = [int][math]::Min([math]::Max([int]$script:Cfg[$fr[0]], $fr[3]), $fr[4])
  $tb.Tag = $fr
  $script:LedFxVal[$fr[0]] = New-Label $tL ('{0} {1}' -f $tb.Value, $fr[5]) 745 $fy 80
  $tb.Add_ValueChanged({ $rr = $this.Tag; $script:Cfg[$rr[0]] = [int]$this.Value; $script:LedFxVal[$rr[0]].Text = ('{0} {1}' -f $this.Value, $rr[5]); Send-LedFx $rr[1] ([int]$this.Value) })
  $tb.Add_MouseUp({ Save-Cfg }); $tb.Add_KeyUp({ Save-Cfg })
  $tL.Controls.Add($tb)
  $fy += 34
}
# Rebond en boucle : un impact simule toutes les 600 ms (mur, raquette J1, mur, raquette J2), jeu en PAUSE.
# Arret automatique si on quitte l'onglet ou si la partie reprend (la carte arrete aussi l'essai d'elle-meme).
$script:LedLoopOn = $false
function Stop-LedLoop {
  if (-not $script:LedLoopOn) { return }
  $script:LedLoopOn = $false
  if ($script:SkrPort -and $script:SkrPort.IsOpen) { try { $script:SkrPort.WriteLine('LEDTEST OFF'); $script:SkrPort.WriteLine('SET LHM 255') } catch {} }
  $btnLedLoop.Text = (T 'btn_ledloop_on'); $lblLedLoop.Text = (T 'ledloop_off'); $lblLedLoop.ForeColor = $script:ClrText2
}
function Start-LedLoop {
  $portName = if ($script:SkrPort -and $script:SkrPort.IsOpen) { $script:SkrPort.PortName } elseif ($script:cmbPortL.SelectedItem) { [string]$script:cmbPortL.SelectedItem } else { $null }
  $sp = Open-SkrPort $portName; if (-not $sp) { return }
  $gi = [math]::Max(0, $cmbLedGame.SelectedIndex)
  try {
    $sp.WriteLine('PAUSE'); Start-Sleep -Milliseconds 300
    foreach ($fr in $script:LedFxRows) { $sp.WriteLine(('SET {0} {1}' -f $fr[1], [int]$script:Cfg[$fr[0]])) }
    $sp.WriteLine(('SET LHM {0}' -f $cmbLedFxMode.SelectedIndex))
    $sp.WriteLine(('LEDGAME 0 {0} 7' -f $gi))
  } catch { $lblLedLoop.Text = (T 'ledtest_fail'); return }
  $txtLog.AppendText("> PAUSE`r`n> LEDGAME 0 $gi 7`r`n")
  $script:LedLoopOn = $true
  $btnLedLoop.Text = (T 'btn_ledloop_off'); $lblLedLoop.Text = (T 'ledloop_on'); $lblLedLoop.ForeColor = $script:ClrOk
}
# Choix de l'effet d'impact : essaye en direct (SET LHM), puis Valider l'enregistre pour le jeu choisi plus haut.
New-Label $tL (T 'lbl_ledfxmode') 10 ($fy + 3) 300 | Out-Null
$cmbLedFxMode = New-Object System.Windows.Forms.ComboBox; $cmbLedFxMode.DropDownStyle = 'DropDownList'
$cmbLedFxMode.Location = New-Object System.Drawing.Point(315, $fy); $cmbLedFxMode.Size = New-Object System.Drawing.Size(300, 24)
foreach ($k in @('led_hit0', 'led_hit1', 'led_hit2', 'led_hit3')) { [void]$cmbLedFxMode.Items.Add((T $k)) }
$cmbLedFxMode.SelectedIndex = [math]::Min(3, [math]::Max(0, [int]$script:Cfg["led$([math]::Max(0, $cmbLedGame.SelectedIndex))_hitMode"]))
$cmbLedFxMode.Add_SelectedIndexChanged({ Send-LedFx 'LHM' $cmbLedFxMode.SelectedIndex })
$tL.Controls.Add($cmbLedFxMode)
$cmbLedGame.Add_SelectedIndexChanged({ $cmbLedFxMode.SelectedIndex = [math]::Min(3, [math]::Max(0, [int]$script:Cfg["led$($cmbLedGame.SelectedIndex)_hitMode"])) })
$fy += 40
$btnLedLoop = New-Btn $tL (T 'btn_ledloop_on') 10 $fy 300 32 { if ($script:LedLoopOn) { Stop-LedLoop } else { Start-LedLoop } }
$btnLedFxOk = New-Btn $tL (T 'btn_ledfxok') 320 $fy 300 32 {
  $g = [math]::Max(0, $cmbLedGame.SelectedIndex); $m = $cmbLedFxMode.SelectedIndex
  $script:Cfg["led$($g)_hitMode"] = $m
  $ctl = $script:LedCtl[$g]['hitMode']; if ($ctl) { $ctl.SelectedIndex = $m }
  Save-Cfg
  $lblLedLoop.Text = (T 'ledfx_saved') -f $cmbLedFxMode.SelectedItem, $cmbLedGame.SelectedItem, $script:Cfg.ledBgPct, $script:Cfg.ledFlashPct, $script:Cfg.ledFlashW
  $lblLedLoop.ForeColor = $script:ClrOk
}
$fy += 40
$lblLedLoop = New-Label $tL (T 'ledloop_off') 10 ($fy + 2) 900 40
$lblLedLoop.ForeColor = $script:ClrText2
$tabs.Add_SelectedIndexChanged({ if ($tabs.SelectedTab -ne $pgLedSnd -or $subLed.SelectedTab -ne $tL) { Stop-LedLoop } })
$subLed.Add_SelectedIndexChanged({ if ($subLed.SelectedTab -ne $tL) { Stop-LedLoop } })
# marge du bas genereuse : la page doit pouvoir defiler jusqu'aux boutons et au message d'etat
$tL.AutoScrollMinSize = New-Object System.Drawing.Size(0, ($fy + 160))

# ---------------- onglet Mode debug (carte connectee pendant le jeu, erreurs en direct) ----------------
$tD = New-Tab (T 'tab_debug') $subDiag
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
$lblDebugStatus.ForeColor = $script:ClrText2
$lblDebugFaults = New-Label $tD (T 'lbl_debugfaults' 0) 700 70 230
$rtfDebug = New-Object System.Windows.Forms.RichTextBox
$rtfDebug.Location = New-Object System.Drawing.Point(10, 204); $rtfDebug.Size = New-Object System.Drawing.Size(920, 170)
$rtfDebug.Anchor = 'Top,Left'
$rtfDebug.ReadOnly = $true; $rtfDebug.Font = New-Object System.Drawing.Font('Consolas', 9)
$rtfDebug.BackColor = [System.Drawing.Color]::Black; $rtfDebug.ForeColor = [System.Drawing.Color]::LightGray
$tD.Controls.Add($rtfDebug)
function Append-DebugLine([string]$line) {
  if ([string]::IsNullOrWhiteSpace($line)) { return }
  if ($line.StartsWith('VIVANT')) {
    try { Update-Dash $line } catch {}
    if ($chkHideVivant -and $chkHideVivant.Checked) {
      if ($script:DebugLogFile) { try { [System.IO.File]::AppendAllText($script:DebugLogFile, '[' + (Get-Date).ToString('HH:mm:ss.fff') + '] ' + $line + "`r`n") } catch {} }
      return
    }
  }
  $ts = (Get-Date).ToString('HH:mm:ss.fff')
  $isFault = ($line -match '^(ARRET|DEFAUT|MESURE ECHEC|HOME ECHEC|UARTTEST ECHEC)' -or $line -match 'REFUSE')
  $start = $rtfDebug.TextLength
  $rtfDebug.AppendText("[$ts] $line`r`n")
  # Journal enregistre automatiquement dans Sorties\journal_debug_<date>.txt (lecture apres la partie).
  if ($script:DebugLogFile) { try { [System.IO.File]::AppendAllText($script:DebugLogFile, "[$ts] $line`r`n") } catch {} }
  $end = $rtfDebug.TextLength
  $rtfDebug.Select($start, $end - $start)
  $style = if ($isFault) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
  $rtfDebug.SelectionColor = if ($isFault) { $script:ClrMagenta } else { [System.Drawing.Color]::LightGray }
  $rtfDebug.SelectionFont = New-Object System.Drawing.Font('Consolas', 9, $style)
  $rtfDebug.Select($end, 0)
  $rtfDebug.ScrollToCaret()
  if ($isFault) {
    $script:DebugFaultCount++
    $lblDebugFaults.Text = (T 'lbl_debugfaults' $script:DebugFaultCount)
    $lblDebugFaults.ForeColor = $script:ClrBad
    if ($chipFault) { Set-DashFault $line }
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
function Toggle-DebugConn {
  $script:DashLast = $null
  if ($script:DebugActive) {
    $script:DebugTimer.Stop()
    $script:DebugActive = $false
    Close-SkrPort
    $btnDebugConn.Text = (T 'btn_debugconn')
    $lblDebugStatus.Text = (T 'status_debugoff'); $lblDebugStatus.ForeColor = $script:ClrText2
  } else {
    if ($script:CalActive) { Stop-EncCal }
    $portOverride = if ($script:cmbPortD.SelectedItem) { [string]$script:cmbPortD.SelectedItem } else { $null }
    $sp2 = Open-SkrPort $portOverride
    if (-not $sp2) { return }
    $script:DebugRxBuf = ''
    $script:DebugActive = $true
    $script:DebugTimer.Start()
    $btnDebugConn.Text = (T 'btn_debugdisc')
    $lblDebugStatus.Text = (T 'status_debugon'); $lblDebugStatus.ForeColor = $script:ClrOk
    $script:DebugLogFile = Join-Path $script:OutDir ('journal_debug_' + (Get-Date).ToString('yyyyMMdd_HHmmss') + '.txt')
    Append-DebugLine (T 'log_debugstart')
    Append-DebugLine ('Journal : ' + $script:DebugLogFile)
  }
}
$btnDebugConn = New-Btn $tD (T 'btn_debugconn') 10 100 220 30 { Toggle-DebugConn }
$chkHideVivant = New-Chk $tD (T 'dbg_hidevivant') 640 104 175 $true
$btnDebugExport = New-Btn $tD (T 'dbg_export') 820 100 110 30 {
  $dlg = New-Object System.Windows.Forms.SaveFileDialog
  $dlg.Filter = 'Texte (*.txt)|*.txt'; $dlg.FileName = 'journal_debug_' + (Get-Date).ToString('yyyyMMdd_HHmmss') + '.txt'
  if (Test-Path $script:OutDir) { $dlg.InitialDirectory = $script:OutDir }
  if ($dlg.ShowDialog() -eq 'OK') {
    try { [System.IO.File]::WriteAllText($dlg.FileName, $rtfDebug.Text, [System.Text.Encoding]::UTF8); $lblStatus.Text = (T 'dbg_exported' $dlg.FileName); $lblStatus.ForeColor = $script:ClrOk } catch {}
  }
}
New-Btn $tD (T 'btn_debugclear') 240 100 150 30 { $rtfDebug.Clear(); $script:DebugFaultCount = 0; $lblDebugFaults.Text = (T 'lbl_debugfaults' 0); $lblDebugFaults.ForeColor = $script:ClrText2 } | Out-Null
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
# La console prend toute la place libre de l'onglet et suit la taille de la fenetre (hauteur mini 120).
$tD.AutoScrollMinSize = New-Object System.Drawing.Size(0, 330)
function Fit-DebugConsole {
  $w = [math]::Max(300, $tD.ClientSize.Width - 20)
  $h = [math]::Max(120, $tD.ClientSize.Height - $rtfDebug.Top - 8)
  $rtfDebug.Size = New-Object System.Drawing.Size($w, $h)
}
$tD.Add_Resize({ Fit-DebugConsole })
# Bouton Agrandir : cache la zone du bas (erreurs de compilation, journal, carte SD) et maximise la fenetre.
$script:ConsoleBig = $false
$script:BottomCtl = @($lblStatus, $lblErr, $lstErr, $btnRep, $txtLog, $lblSd, $cmbSd, $btnSdRefresh, $btnCopy, $btnSdOutdir, $btnSdInstall, $btnSdEject)
function Set-ConsoleBig([bool]$big) {
  if ($big -eq $script:ConsoleBig) { return }
  if ($big) {
    $script:TabsGap = $form.ClientSize.Height - $tabs.Bottom
    $script:PrevState = $form.WindowState
    foreach ($c in $script:BottomCtl) { if ($c) { $c.Visible = $false } }
    $form.WindowState = 'Maximized'
    $tabs.Height = $form.ClientSize.Height - $tabs.Top - 8
    $btnDebugBig.Text = (T 'btn_debugsmall')
  } else {
    $form.WindowState = $script:PrevState
    $tabs.Height = [math]::Max(200, $form.ClientSize.Height - $tabs.Top - $script:TabsGap)
    foreach ($c in $script:BottomCtl) { if ($c) { $c.Visible = $true } }
    $btnDebugBig.Text = (T 'btn_debugbig')
  }
  $script:ConsoleBig = $big
  Layout-Main
  Fit-DebugConsole
}
$btnDebugBig = New-Btn $tD (T 'btn_debugbig') 400 100 230 30 { Set-ConsoleBig (-not $script:ConsoleBig) }
$tabs.Add_SelectedIndexChanged({ if ($tabs.SelectedTab -ne $pgDiag -or $subDiag.SelectedTab -ne $tD) { Set-ConsoleBig $false } })
$subDiag.Add_SelectedIndexChanged({ if ($subDiag.SelectedTab -ne $tD) { Set-ConsoleBig $false } })

# ---------------- onglet Calibration codeurs (barres en temps reel + correction sens/sensibilite) ----------------
$tC = New-Tab (T 'tab_encal') $subMeca
New-Label $tC (T 'sec_encal') 10 8 600 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tC (T 'lbl_encalhint') 10 28 1000 34 | Out-Null
New-Label $tC (T 'lbl_measureport') 10 70 100 | Out-Null
$script:cmbPortC = New-Object System.Windows.Forms.ComboBox
$script:cmbPortC.Location = New-Object System.Drawing.Point(115, 67); $script:cmbPortC.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortC.DropDownStyle = 'DropDownList'
$tC.Controls.Add($script:cmbPortC)
New-Btn $tC (T 'btn_refreshport') 265 66 150 24 { Refresh-SkrPorts } | Out-Null
$lblCalStatus = New-Label $tC (T 'status_encaloff') 640 70 390
$lblCalStatus.ForeColor = $script:ClrText2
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
  $script:CalVal[$i].ForeColor = if ($script:CalBack[$i] -gt 0) { $script:ClrBusy } else { $script:ClrText }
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
  $lblCalStatus.Text = (T 'status_encalapplied' $n); $lblCalStatus.ForeColor = $script:ClrOk
}
$calZeroClick = { Reset-CalPlayer ([int]$this.Tag) }

for ($i = 0; $i -lt 2; $i++) {
  $y = 108 + $i * 96
  New-Label $tC (T 'lbl_encalplayer' ($i + 1)) 10 ($y + 4) 95 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
  $bar = New-Object System.Windows.Forms.Panel
  $bar.Location = New-Object System.Drawing.Point(110, $y); $bar.Size = New-Object System.Drawing.Size(420, 26)
  $bar.BorderStyle = 'FixedSingle'; $bar.BackColor = $script:ClrInput
  $mid = New-Object System.Windows.Forms.Panel
  $mid.BackColor = $script:ClrText2; $mid.Size = New-Object System.Drawing.Size(2, 24)
  $mid.Location = New-Object System.Drawing.Point(([int]($bar.ClientSize.Width / 2) - 1), 0)
  $fill = New-Object System.Windows.Forms.Panel
  $fill.BackColor = $script:ClrCyan; $fill.Size = New-Object System.Drawing.Size(0, 24)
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
  $lblCalStatus.Text = (T 'status_encaloff'); $lblCalStatus.ForeColor = $script:ClrText2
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
  $lblCalStatus.Text = (T 'status_encalon'); $lblCalStatus.ForeColor = $script:ClrOk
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
      $lblCalStatus.Text = $line; $lblCalStatus.ForeColor = $script:ClrBad
    }
  }
})
$btnCalConn = New-Btn $tC (T 'btn_encalstart') 425 66 205 26 { if ($script:CalActive) { Stop-EncCal } else { Start-EncCal } }
Refresh-PortCombo $script:cmbPortC
$tC.AutoScrollMinSize = New-Object System.Drawing.Size(0, 310)

# ---------------- onglet Test course (firmware du jeu, commande MEASURE : butee MIN puis butee MAX par axe) ----------------
$tM = New-Tab (T 'tab_travel') $subMeca
New-Label $tM (T 'sec_travel') 10 8 700 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
$lblTravelWarn = New-Label $tM (T 'lbl_travelwarn') 10 28 1000 34
$lblTravelWarn.ForeColor = $script:ClrBad
New-Label $tM (T 'lbl_measureport') 10 73 100 | Out-Null
$script:cmbPortM = New-Object System.Windows.Forms.ComboBox
$script:cmbPortM.Location = New-Object System.Drawing.Point(115, 70); $script:cmbPortM.Size = New-Object System.Drawing.Size(140, 22)
$script:cmbPortM.DropDownStyle = 'DropDownList'
$tM.Controls.Add($script:cmbPortM)
New-Btn $tM (T 'btn_refreshport') 265 69 150 24 { Refresh-PortCombo $script:cmbPortM } | Out-Null
New-Label $tM (T 'lbl_travelcol_axis') 10 108 200 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tM (T 'lbl_travelcol_now') 215 108 160 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tM (T 'lbl_travelcol_res') 520 108 330 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
# code firmware, cle du nom, champ du Studio (Reglages SKR)
$script:TravelAxes = @(
  @{ code = 'X';  key = 'speed_axis_x';  field = $nTx },
  @{ code = 'E0'; key = 'speed_axis_e0'; field = $nTe0 },
  @{ code = 'Y';  key = 'speed_axis_y';  field = $nTy },
  @{ code = 'Z';  key = 'speed_axis_z';  field = $nTz })
$script:TravelRes = @{}
function Update-TravelNow {
  foreach ($a in $script:TravelAxes) { $a.now.Text = (T 'travel_now' @((Fmt ([double]$a.field.Value)), [int][math]::Round([double]$a.field.Value * 80))) }
}
function Run-TravelMeasure($a) {
  if ($script:CalActive) { Stop-EncCal }
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return $false }
  $portOverride = if ($script:cmbPortM.SelectedItem) { [string]$script:cmbPortM.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return $false }
  Set-Busy $true
  $a.res.Text = (T 'travel_running'); $a.res.ForeColor = $script:ClrBusy
  $txtLog.AppendText('> PAUSE' + "`r`n> MEASURE " + $a.code + "`r`n")
  try { $sp.DiscardInBuffer(); $sp.WriteLine('PAUSE'); Start-Sleep -Milliseconds 400; $sp.WriteLine('MEASURE ' + $a.code) } catch { Set-Busy $false; $a.res.Text = (T 'travel_fail'); $a.res.ForeColor = $script:ClrBad; return $false }
  $deadline = (Get-Date).AddMinutes(4)
  $steps = $null; $ok = $false
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r")
    $txtLog.AppendText($line + "`r`n")
    if ($line -match '^MESURE RESULTAT .*PAS=(\d+)') { $steps = [int]$Matches[1]; continue }
    if ($line -like 'MESURE OK*') { $ok = $true; break }
    if ($line -like 'MESURE ECHEC*' -or $line -like 'MESURE REFUSE*' -or $line -like 'MESURE : AXE*' -or $line -like 'PAUSE requise*' -or $line -like 'ARRET*') { break }
  }
  Set-Busy $false
  Close-SkrPort
  if ($ok -and $steps) {
    $script:TravelRes[$a.code] = $steps
    $diff = $steps / 80.0 - [double]$a.field.Value
    $a.res.Text = (T 'travel_result' @($steps, (Fmt ([math]::Round($steps / 80.0, 2))), (Fmt ([math]::Round($diff, 2)))))
    $a.res.ForeColor = $script:ClrOk
    $a.apply.Enabled = $true
    return $true
  }
  $a.res.Text = (T 'travel_fail'); $a.res.ForeColor = $script:ClrBad
  return $false
}
function Get-TravelAxis([string]$code) { foreach ($x in $script:TravelAxes) { if ($x.code -eq $code) { return $x } }; return $null }
function Apply-Travel($a) {
  $steps = $script:TravelRes[$a.code]; if (-not $steps) { return }
  $mm = [math]::Round($steps / 80.0, 2)
  if ($mm -lt [double]$a.field.Minimum -or $mm -gt [double]$a.field.Maximum) { [System.Windows.Forms.MessageBox]::Show((T 'msg_travelrange' $mm), 'Smash Makers Studio') | Out-Null; return }
  $a.field.Value = [decimal]$mm
  Read-UiToCfg
  Update-TravelNow
  $a.res.Text = (T 'travel_applied' @((Fmt $mm), $steps)); $a.res.ForeColor = $script:ClrOk
}
$ty = 136
foreach ($a in $script:TravelAxes) {
  New-Label $tM (T $a.key) 10 ($ty + 4) 200 | Out-Null
  $a.now = New-Label $tM '' 215 ($ty + 4) 180
  $a.run = New-Btn $tM (T 'btn_travelrun') 400 $ty 110 26 { [void](Run-TravelMeasure (Get-TravelAxis $this.Tag)) }
  $a.res = New-Label $tM (T 'speed_idle') 520 ($ty + 4) 330
  $a.res.ForeColor = $script:ClrText2
  $a.apply = New-Btn $tM (T 'btn_travelapply') 860 $ty 160 26 { Apply-Travel (Get-TravelAxis $this.Tag) }
  $a.run.Tag = $a.code; $a.apply.Tag = $a.code
  $a.apply.Enabled = $false
  $ty += 36
}
New-Btn $tM (T 'btn_travelall') 10 ($ty + 6) 260 30 { foreach ($a in $script:TravelAxes) { if (-not (Run-TravelMeasure $a)) { break } } } | Out-Null
New-Label $tM (T 'lbl_travelhint') 10 ($ty + 48) 1010 52 | Out-Null
foreach ($a in $script:TravelAxes) { $a.field.Add_ValueChanged({ Update-TravelNow }) }
Update-TravelNow
Refresh-PortCombo $script:cmbPortM
$tM.AutoScrollMinSize = New-Object System.Drawing.Size(0, ($ty + 110))
# --- Reglage du placement balle / raquette en direct (commandes PLACE / RECUL du firmware du jeu) ---
$py = $ty + 112
New-Label $tM (T 'sec_place') 10 $py 900 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tM (T 'lbl_placehint') 10 ($py + 22) 1010 52 | Out-Null
$script:PlacePort = $null
$lblPlaceStatus = New-Label $tM (T 'place_idle') 10 ($py + 82) 1010 20
$lblPlaceStatus.ForeColor = $script:ClrText2
function Send-PlaceCmd([string]$cmd) {
  $sp = $script:PlacePort
  if (-not $sp -or -not $sp.IsOpen) { $lblPlaceStatus.Text = (T 'place_notconnected'); $lblPlaceStatus.ForeColor = $script:ClrBad; return }
  $txtLog.AppendText('> ' + $cmd + "`r`n")
  try { $sp.DiscardInBuffer(); $sp.WriteLine($cmd) } catch { $lblPlaceStatus.Text = (T 'place_fail'); $lblPlaceStatus.ForeColor = $script:ClrBad; return }
  $deadline = (Get-Date).AddMilliseconds(800)
  while ((Get-Date) -lt $deadline) {
    [System.Windows.Forms.Application]::DoEvents()
    $line = $null
    try { $line = $sp.ReadLine() } catch [System.TimeoutException] { continue } catch { break }
    if ([string]::IsNullOrEmpty($line)) { continue }
    $line = $line.TrimEnd("`r"); $txtLog.AppendText($line + "`r`n")
    if ($line -like 'PLACEMENT SERVICE=*') { $lblPlaceStatus.Text = $line; $lblPlaceStatus.ForeColor = $script:ClrOk; return }
    if ($line -like 'PLACEMENT ECHEC*') { $lblPlaceStatus.Text = $line; $lblPlaceStatus.ForeColor = $script:ClrBad; return }
  }
  $lblPlaceStatus.Text = (T 'place_noreply'); $lblPlaceStatus.ForeColor = $script:ClrBusy
}
function Connect-Place {
  if ($script:PlacePort -and $script:PlacePort.IsOpen) { Close-SkrPort; $script:PlacePort = $null; $btnPlaceConn.Text = (T 'btn_placeconnect'); $lblPlaceStatus.Text = (T 'place_idle'); $lblPlaceStatus.ForeColor = $script:ClrText2; return }
  if ($script:CalActive) { Stop-EncCal }
  if ($script:DebugActive) { [System.Windows.Forms.MessageBox]::Show((T 'msg_encaldebug'), 'Smash Makers Studio') | Out-Null; return }
  $portOverride = if ($script:cmbPortM.SelectedItem) { [string]$script:cmbPortM.SelectedItem } else { $null }
  $sp = Open-SkrPort $portOverride
  if (-not $sp) { return }
  $sp.ReadTimeout = 100
  $script:PlacePort = $sp
  $btnPlaceConn.Text = (T 'btn_placedisconnect')
  # La carte repart des valeurs compilees : on lui envoie celles affichees.
  Send-PlaceCmd ('RECUL J1 {0}' -f [int][math]::Round([double]$nPlaceJ1.Value * 10))
  Send-PlaceCmd ('RECUL J2 {0}' -f [int][math]::Round([double]$nPlaceJ2.Value * 10))
}
$btnPlaceConn = New-Btn $tM (T 'btn_placeconnect') 10 ($py + 108) 200 28 { Connect-Place }
New-Btn $tM (T 'btn_placej1') 220 ($py + 108) 180 28 { Send-PlaceCmd 'PLACE J1' } | Out-Null
New-Btn $tM (T 'btn_placej2') 410 ($py + 108) 180 28 { Send-PlaceCmd 'PLACE J2' } | Out-Null
New-Label $tM (T 'lbl_reboundj1') 10 ($py + 150) 260 | Out-Null
$nPlaceJ1 = New-Num $tM 275 ($py + 148) 0 30 1 ([double]$nRebJ1.Value)
$nPlaceJ1.Increment = 0.5
New-Label $tM (T 'lbl_reboundj2') 410 ($py + 150) 220 | Out-Null
$nPlaceJ2 = New-Num $tM 635 ($py + 148) 0 30 1 ([double]$nRebJ2.Value)
$nPlaceJ2.Increment = 0.5
$nPlaceJ1.Add_ValueChanged({ if ($script:PlacePort) { Send-PlaceCmd ('RECUL J1 {0}' -f [int][math]::Round([double]$nPlaceJ1.Value * 10)) } })
$nPlaceJ2.Add_ValueChanged({ if ($script:PlacePort) { Send-PlaceCmd ('RECUL J2 {0}' -f [int][math]::Round([double]$nPlaceJ2.Value * 10)) } })
New-Btn $tM (T 'btn_placesave') 10 ($py + 186) 300 30 {
  $nRebJ1.Value = $nPlaceJ1.Value; $nRebJ2.Value = $nPlaceJ2.Value
  Read-UiToCfg
  $lblPlaceStatus.Text = (T 'place_saved' @((Fmt ([double]$nPlaceJ1.Value)), (Fmt ([double]$nPlaceJ2.Value)))); $lblPlaceStatus.ForeColor = $script:ClrOk
} | Out-Null
$tM.AutoScrollMinSize = New-Object System.Drawing.Size(0, ($py + 240))


# ---------------- onglet Plan du terrain (calcul seul, aucune commande envoyee a la carte) ----------------
$tP = New-Tab (T 'tab_plan') $subMeca
New-Label $tP (T 'sec_plan') 10 8 900 | ForEach-Object { $_.Font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold) }
New-Label $tP (T 'lbl_plannote') 10 28 1000 34 | Out-Null
New-Label $tP (T 'lbl_planball') 10 72 330 | Out-Null
$nPlanBall = New-Num $tP 345 70 5 80 1 20
New-Label $tP (T 'lbl_planpaddle') 10 102 330 | Out-Null
$nPlanPaddle = New-Num $tP 345 100 30 100 0 ([int]$script:Cfg.paddleMm)
New-Label $tP (T 'lbl_planled') 10 132 330 | Out-Null
$nPlanLed = New-Num $tP 345 130 0 60 1 10
New-Label $tP (T 'lbl_planwinw') 10 162 330 | Out-Null
$nPlanWinW = New-Num $tP 345 160 300 1200 0 700
New-Label $tP (T 'lbl_planwinl') 10 192 330 | Out-Null
$nPlanWinL = New-Num $tP 345 190 300 1200 0 760
New-Label $tP (T 'lbl_planstripe') 10 222 330 | Out-Null
$nPlanStripe = New-Num $tP 345 220 0 30 0 6
New-Label $tP (T 'lbl_plandash') 10 252 330 | Out-Null
$nPlanDash = New-Num $tP 345 250 5 80 0 20
$txtPlan = New-Object System.Windows.Forms.TextBox
$txtPlan.Location = New-Object System.Drawing.Point(10, 322); $txtPlan.Size = New-Object System.Drawing.Size(520, 400)
$txtPlan.Multiline = $true; $txtPlan.ReadOnly = $true; $txtPlan.ScrollBars = 'Vertical'
$txtPlan.Font = New-Object System.Drawing.Font('Consolas', 9); $tP.Controls.Add($txtPlan)
$picPlan = New-Object System.Windows.Forms.PictureBox
$picPlan.Location = New-Object System.Drawing.Point(545, 70); $picPlan.Size = New-Object System.Drawing.Size(460, 612)
$picPlan.BackColor = [System.Drawing.Color]::FromArgb(24, 24, 28); $tP.Controls.Add($picPlan)
$script:PlanData = $null

function Update-Plan {
  Read-UiToCfg
  $c = $script:Cfg
  $inv = [System.Globalization.CultureInfo]::InvariantCulture
  function PlanFmt($v) { ([double]$v).ToString('0.0', [System.Globalization.CultureInfo]::GetCultureInfo('fr-FR')) }
  # Meme calcul que le firmware (mechanical_profile.h) : course commune = plus petite course X/Z/E0, arrondie a 2 mm.
  $minTravel = [math]::Min([math]::Min([double]$c.travelXmm, [double]$c.travelZmm), [double]$c.travelE0mm)
  $common = [math]::Floor($minTravel * 80 / 160) * 160 / 80
  $travelY = [double]$c.travelYmm
  $ball = [double]$nPlanBall.Value; $paddle = [double]$nPlanPaddle.Value; $led = [double]$nPlanLed.Value
  $clear = 5.0                                    # marge balle / bord du firmware (safe_playfield.h)
  $zMin = $ball / 2 + $clear; $zMax = $common - $zMin
  $lineJ1 = [double]$c.serveMarginMm + [double]$c.reboundExtraJ1mm
  $lineJ2 = $travelY - [double]$c.serveMarginMm - [double]$c.reboundExtraJ2mm
  $fieldW = [math]::Max($common + $paddle, $common + $ball)   # les raquettes depassent de la moitie de leur largeur
  $fieldL = $travelY + $ball                                  # la balle va jusqu'aux butees Y (effet de sortie)
  $ledW = $fieldW + 2 * $led; $ledL = $fieldL + 2 * $led
  $winW = [double]$nPlanWinW.Value; $winL = [double]$nPlanWinL.Value
  # Bandes blanches facon Atari : une le long de chaque mur de rebond (bord interieur la ou s'arrete le bord de la balle),
  # entre les deux lignes de frappe, et une ligne centrale en pointilles (tiret = espace).
  $stripe = [double]$nPlanStripe.Value; $dash = [double]$nPlanDash.Value
  $wallLo = $clear; $wallHi = $common - $clear
  $sideLen = $lineJ2 - $lineJ1; $centerY = $travelY / 2
  $netLen = $wallHi - $wallLo; $dashCount = [math]::Floor(($netLen + $dash) / (2 * $dash))
  $lines = @(
    (T 'plan_head'),
    '',
    ((T 'plan_common') -f (PlanFmt $common), (PlanFmt ($common / 2))),
    ((T 'plan_y') -f (PlanFmt $travelY)),
    '',
    (T 'plan_axes'),
    ((T 'plan_paddle') -f (PlanFmt 0), (PlanFmt ($common / 2)), (PlanFmt $common), (PlanFmt (-$paddle / 2)), (PlanFmt ($common + $paddle / 2))),
    ((T 'plan_ballz') -f (PlanFmt $zMin), (PlanFmt ($common / 2)), (PlanFmt $zMax)),
    ((T 'plan_bally') -f (PlanFmt 0), (PlanFmt ($travelY / 2)), (PlanFmt $travelY)),
    ((T 'plan_lines') -f (PlanFmt $lineJ1), (PlanFmt $lineJ2)),
    '',
    ((T 'plan_field') -f (PlanFmt $fieldW), (PlanFmt $fieldL)),
    ((T 'plan_led') -f (PlanFmt $led), (PlanFmt $ledW), (PlanFmt $ledL)),
    ((T 'plan_win') -f (PlanFmt $winW), (PlanFmt $winL), (PlanFmt (($winW - $ledW) / 2)), (PlanFmt (($winL - $ledL) / 2))),
    '',
    (T 'plan_stripes'),
    ((T 'plan_side') -f (PlanFmt $stripe), (PlanFmt $sideLen), (PlanFmt ($wallLo - $stripe)), (PlanFmt $wallLo), (PlanFmt $wallHi), (PlanFmt ($wallHi + $stripe)), (PlanFmt $lineJ1), (PlanFmt $lineJ2)),
    ((T 'plan_net') -f (PlanFmt $centerY), (PlanFmt $stripe), $dashCount, (PlanFmt $dash), (PlanFmt $dash)),
    (T 'plan_vinyl'),
    '',
    (T 'plan_foot')
  )
  $txtPlan.Text = ($lines -join "`r`n")
  $script:PlanData = @{ common = $common; travelY = $travelY; ball = $ball; paddle = $paddle; fieldW = $fieldW; fieldL = $fieldL; ledW = $ledW; ledL = $ledL; winW = $winW; winL = $winL; lineJ1 = $lineJ1; lineJ2 = $lineJ2; zMin = $zMin; zMax = $zMax; stripe = $stripe; dash = $dash; wallLo = $wallLo; wallHi = $wallHi; centerY = $centerY }
  $picPlan.Invalidate()
}

$picPlan.Add_Paint({
  param($s, $e)
  $d = $script:PlanData; if (-not $d) { return }
  $g = $e.Graphics; $g.SmoothingMode = 'AntiAlias'; $g.Clear([System.Drawing.Color]::White)
  # Vue de dessus, J1 en bas. Lisible sans couleurs : chaque cadre a son style de trait ET son nom ecrit dessus.
  $W = [math]::Max($d.winW, $d.ledW) + 40; $L = [math]::Max($d.winL, $d.ledL) + 70
  $k = [math]::Min(($s.Width - 20) / $W, ($s.Height - 20) / $L)
  $cx = $s.Width / 2; $cy = $s.Height / 2 + 10
  $font = New-Object System.Drawing.Font('Segoe UI', 8, [System.Drawing.FontStyle]::Bold)
  $black = [System.Drawing.Brushes]::Black; $white = [System.Drawing.Brushes]::White
  function PlanBox($w, $l, $pen, $text, $where) {
    $x = $cx - $w * $k / 2; $y = $cy - $l * $k / 2
    $g.DrawRectangle($pen, [single]$x, [single]$y, [single]($w * $k), [single]($l * $k))
    $sz = $g.MeasureString($text, $font)
    $tx = if ($where -eq 'L') { $x + 4 } elseif ($where -eq 'R') { $x + $w * $k - $sz.Width - 4 } else { $cx - $sz.Width / 2 }
    $ty = $y - $sz.Height / 2
    $g.FillRectangle($white, [single]$tx, [single]$ty, [single]$sz.Width, [single]$sz.Height)
    $g.DrawString($text, $font, $black, [single]$tx, [single]$ty)
  }
  $penWin = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1); $penWin.DashStyle = 'Dash'
  $penLed = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 4)
  $penField = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1); $penField.DashStyle = 'Dot'
  $y0 = $cy + $d.fieldL * $k / 2 - $d.ball / 2 * $k
  $xz = { param($z) $cx + ($z - $d.common / 2) * $k }
  # Bandes blanches du terrain : hachurees (gris), avec leur nom
  if ($d.stripe -gt 0) {
    $hb = New-Object System.Drawing.Drawing2D.HatchBrush([System.Drawing.Drawing2D.HatchStyle]::ForwardDiagonal, [System.Drawing.Color]::Black, [System.Drawing.Color]::White)
    $yTop = $y0 - $d.lineJ2 * $k; $hSide = ($d.lineJ2 - $d.lineJ1) * $k; $sw = [math]::Max(3, $d.stripe * $k)
    foreach ($zx in @((& $xz ($d.wallLo - $d.stripe)), (& $xz $d.wallHi))) {
      $g.FillRectangle($hb, [single]$zx, [single]$yTop, [single]$sw, [single]$hSide)
      $g.DrawRectangle([System.Drawing.Pens]::Black, [single]$zx, [single]$yTop, [single]$sw, [single]$hSide)
    }
    $yc = $y0 - $d.centerY * $k - $sw / 2; $z = $d.wallLo
    while ($z -lt $d.wallHi) { $len = [math]::Min($d.dash, $d.wallHi - $z); $g.FillRectangle($black, [single](& $xz $z), [single]$yc, [single]($len * $k), [single]$sw); $z += 2 * $d.dash }
    $g.DrawString((T 'plan_lbl_net'), $font, $black, [single](& $xz $d.wallLo), [single]($yc - 16))
  }
  # Raquettes au centre, sur leur ligne de frappe
  foreach ($pl in @(@($d.lineJ1, 'J1'), @($d.lineJ2, 'J2'))) {
    $py = $y0 - $pl[0] * $k
    $g.FillRectangle($black, [single]($cx - $d.paddle * $k / 2), [single]($py - 4), [single]($d.paddle * $k), [single]8)
    $g.DrawString(((T 'plan_lbl_paddle') -f $pl[1]), $font, $black, [single]($cx + $d.paddle * $k / 2 + 4), [single]($py - 8))
  }
  $g.FillEllipse($white, [single]($cx - $d.ball * $k / 2), [single]($cy - $d.ball * $k / 2), [single]($d.ball * $k), [single]($d.ball * $k))
  $g.DrawEllipse((New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2)), [single]($cx - $d.ball * $k / 2), [single]($cy - $d.ball * $k / 2), [single]($d.ball * $k), [single]($d.ball * $k))
  # Cadres avec nom + taille ecrits dessus (gauche, centre, droite pour ne pas se chevaucher)
  PlanBox $d.winW $d.winL $penWin ((T 'plan_lbl_win') -f [math]::Round($d.winW), [math]::Round($d.winL)) 'L'
  PlanBox $d.ledW $d.ledL $penLed ((T 'plan_lbl_led') -f [math]::Round($d.ledW), [math]::Round($d.ledL)) 'C'
  PlanBox $d.fieldW $d.fieldL $penField ((T 'plan_lbl_field') -f [math]::Round($d.fieldW), [math]::Round($d.fieldL)) 'R'
})
New-Btn $tP (T 'btn_plancalc') 10 282 250 30 { Update-Plan } | Out-Null
$tP.AutoScrollMinSize = New-Object System.Drawing.Size(1010, 740)
$tP.Add_Enter({ Update-Plan })

# ---------------- onglet Jeu final ----------------
$tF = New-Tab (T 'tab_final') $subDiag
# Jeu final en premier : on retire puis rajoute Mode debug (Insert ne marche pas avant l'affichage de la fenetre)
$subDiag.TabPages.Remove($tD); $subDiag.TabPages.Add($tD)
$btnJeu = New-Btn $tF (T 'btn_jeu') 10 10 320 40 { Start-Build $script:SkrDir 'skr_smash' 'JEU_SKR' 'SKR' '' }
New-Label $tF (T 'lbl_jeu') 340 22 600 | Out-Null
function Get-EspEnv { if ($cEspSd.Checked) { 'waveshare_game_sd' } else { 'waveshare_game' } }
function Get-EspName { if ($cEspSd.Checked) { 'ESP32_jeu_SD' } else { 'ESP32_jeu' } }
$btnEsp = New-Btn $tF (T 'btn_esp') 10 60 320 36 { Start-Build $script:EspDir (Get-EspEnv) (Get-EspName) 'ESP' '' }
$btnEspUp = New-Btn $tF (T 'btn_espup') 10 104 320 36 { Start-Build $script:EspDir (Get-EspEnv) (Get-EspName) 'ESP' 'upload' }
New-Label $tF (T 'lbl_espnote') 340 72 600 40 | Out-Null
$cEspSd = New-Chk $tF (T 'chk_espsd') 10 150 900 ([int]$script:Cfg.espSd -eq 1)
$btnEspCopy = New-Btn $tF (T 'btn_espcopy') 10 180 420 34 { Do-CopyEspSd }
New-Label $tF (T 'lbl_espsd') 440 178 480 40 | Out-Null
# Firmware de demonstration pour filmer : IA contre IA, partie en 3 points (skr_film). Le jeu n'est pas modifie.
New-Btn $tF (T 'btn_film') 10 228 420 34 { Start-Build $script:SkrDir 'skr_film' 'FILM_IA_contre_IA' 'SKR' '' } | Out-Null
New-Label $tF (T 'lbl_film') 440 226 520 40 | Out-Null
# Jeu joue par les deux IA dans le firmware FILM (FILM_GAME).
New-Label $tF (T 'lbl_filmgame') 10 274 200 | Out-Null
$cmbFilmGame = New-Object System.Windows.Forms.ComboBox
$cmbFilmGame.Location = New-Object System.Drawing.Point(215, 271); $cmbFilmGame.Size = New-Object System.Drawing.Size(215, 22)
$cmbFilmGame.DropDownStyle = 'DropDownList'
foreach ($g in @('Smash Makers', 'Smash Hockey', 'Strange Makers')) { [void]$cmbFilmGame.Items.Add($g) }
$cmbFilmGame.SelectedIndex = [math]::Min([math]::Max([int]$script:Cfg.filmGame, 0), 2)
$cmbFilmGame.Add_SelectedIndexChanged({ $script:Cfg.filmGame = $cmbFilmGame.SelectedIndex; Save-Cfg })
$tF.Controls.Add($cmbFilmGame)
New-Label $tF (T 'lbl_filmgamenote') 440 274 520 40 | Out-Null
# ---------------- onglet Tableau de bord (ligne VIVANT de la SKR toutes les 2 s, commandes rapides) ----------------
# Meme presentation que la maquette : cartes arrondies, boutons avec icone, jauges et pastilles d'etat.
# Lisible pour un daltonien : chaque etat est ecrit en toutes lettres avec un symbole, jamais par la couleur seule.
$pgDash.AutoScroll = $true
$script:FontDash = New-Object System.Drawing.Font('Segoe UI', 11)
$script:FontDashSmall = New-Object System.Drawing.Font('Segoe UI', 10)
function New-Card($title) {
  $p = New-Object SmashUi.RoundPanel; $p.BackColor = $script:ClrCard; $p.Radius = 12; $pgDash.Controls.Add($p)
  if ($title) {
    $l = New-Object System.Windows.Forms.Label; $l.Text = $title; $l.Font = $script:FontDashSmall; $l.ForeColor = $script:ClrText2
    $l.AutoSize = $true; $l.Location = New-Object System.Drawing.Point(16, 10); $p.Controls.Add($l)
  }
  $p
}
function New-DashLabel($parent, $text, $font, $color) {
  $l = New-Object System.Windows.Forms.Label; $l.Text = $text; $l.Font = $font; $l.ForeColor = $color; $l.AutoSize = $false
  $parent.Controls.Add($l); $l
}
function New-Chip($parent, $text, $color, $dashed) {
  $c = New-Object SmashUi.Chip; $c.Text = $text; $c.Font = $script:FontDashSmall; $c.ForeColor = $color; $c.BorderColor = $color
  $c.Dashed = $dashed; $c.Height = 30; $parent.Controls.Add($c); $c.FitWidth(); $c
}
function New-DashBtn($parent, $text, [int]$icon, $handler) {
  $b = New-Object SmashUi.RoundButton; $b.Text = $text; if ($icon) { $b.Icon = [string][char]$icon }
  $b.Radius = 10; $b.Font = $script:FontDash; $b.BackColor = $script:ClrCard; $b.ForeColor = $script:ClrText
  $b.Add_Click($handler); $parent.Controls.Add($b); $b
}
function Set-ChipState($c, [string]$text, $color) { $c.Text = $text; $c.ForeColor = $color; $c.BorderColor = $color; $c.FitWidth(); $c.Invalidate() }
# Port de la SKR detecte tout seul (USB STMicroelectronics VID 0483) ; sinon le port choisi dans Mode debug.
function Find-SkrPort {
  try {
    foreach ($d in (Get-CimInstance -ClassName Win32_PnPEntity -Filter "Name LIKE '%(COM%'" -ErrorAction Stop)) {
      if ([string]$d.PNPDeviceID -match 'VID_0483' -and [string]$d.Name -match '\((COM\d+)\)') { return $Matches[1] }
    }
  } catch {}
  return $null
}
$script:DashAuto = $false
$script:DashLast = $null
$script:DashPaused = $false
# Carte connexion
$cDashConn = New-Card ''
$lblDashIcon = New-DashLabel $cDashConn ([string][char]0xE703) (New-Object System.Drawing.Font('Segoe MDL2 Assets', 14)) $script:ClrCyan
$lblDashPort = New-DashLabel $cDashConn ((T 'dash_port') -f (T 'dash_noport')) $script:FontDash $script:ClrText
$chipDash = New-Chip $cDashConn (T 'dash_chip_off') $script:ClrText2 $false
$btnDashConn = New-DashBtn $cDashConn (T 'dash_connect') 0 { Dash-Connect }
$btnDashConn.BackColor = $script:ClrInput; $btnDashConn.Font = $script:FontDashSmall; $btnDashConn.Radius = 8
# Commandes : HOME, ARM, PAUSE / REPRISE (selon l'etat de la table) et STOP (rouge, gras)
$bDashHome = New-DashBtn $pgDash (T 'dash_home') 0xE80F { Send-DashCmd 'HOME' }
$bDashArm = New-DashBtn $pgDash (T 'dash_arm') 0xEA18 { Send-DashCmd 'ARM' }
$bDashPause = New-DashBtn $pgDash (T 'dash_pauseresume') 0xE769 { if ($script:DashPaused) { Send-DashCmd 'RESUME' } else { Send-DashCmd 'PAUSE' } }
$bDashStop = New-DashBtn $pgDash (T 'dash_stop') 0xE71A { Send-DashCmd 'STOP' }
$bDashStop.BackColor = $script:ClrStop; $bDashStop.ForeColor = [System.Drawing.Color]::White
$bDashStop.Font = New-Object System.Drawing.Font('Segoe UI', 11, [System.Drawing.FontStyle]::Bold)
# Etat des 2 cartes
$cDashSkr = New-Card 'SKR'
$lblDashSkr = New-DashLabel $cDashSkr (T 'dash_off') $script:FontDash $script:ClrText
$cDashEsp = New-Card 'ESP32-S3'
$lblDashEsp = New-DashLabel $cDashEsp (T 'dash_off') $script:FontDash $script:ClrText
# Jeu + score
$cDashScore = New-Card ''
$lblDashGame = New-DashLabel $cDashScore '-' $script:FontDash $script:ClrText2
$lblDashGame.TextAlign = 'MiddleLeft'
$lblDashScore = New-DashLabel $cDashScore 'J1  -  J2' (New-Object System.Drawing.Font('Segoe UI', 22, [System.Drawing.FontStyle]::Bold)) $script:ClrText
$lblDashScore.TextAlign = 'MiddleRight'
# Jauges + pastilles
$cDashG = New-Card ''
$script:Gauges = @()
foreach ($gn in @('ISR_CPU', 'ESP C0', 'ESP C1')) {
  $gl = New-DashLabel $cDashG $gn $script:FontDash $script:ClrText; $gl.TextAlign = 'MiddleLeft'
  $gg = New-Object SmashUi.Gauge; $gg.Fill = $script:ClrCyan; $gg.Track = (Rgb 51 54 63); $cDashG.Controls.Add($gg)
  $gv = New-DashLabel $cDashG '-' $script:FontDash $script:ClrText; $gv.TextAlign = 'MiddleRight'
  $script:Gauges += @{ lbl = $gl; g = $gg; val = $gv }
}
$chipCrc = New-Chip $cDashG ((T 'dash_crc') -f '-') $script:ClrText2 $false
$chipArm = New-Chip $cDashG ((T 'dash_arm_cnt') -f '-', '-') $script:ClrText2 $false
$chipRej = New-Chip $cDashG ((T 'dash_rej') -f '-') $script:ClrText2 $false
$chipFault = New-Chip $cDashG (T 'dash_nofault') $script:ClrMagenta $true
function Layout-Chips {
  $x = 16
  foreach ($c in @($chipCrc, $chipArm, $chipRej, $chipFault)) { $c.FitWidth(); if ($c.Width -gt 520) { $c.Width = 520 }; $c.Location = New-Object System.Drawing.Point($x, 116); $x += $c.Width + 10 }
}
function Place-ConnRow {
  $cw = $cDashConn.Width
  $chipDash.FitWidth(); $chipDash.Location = New-Object System.Drawing.Point(($cw - 16 - $chipDash.Width), 12)
  $btnDashConn.SetBounds(($chipDash.Left - 12 - 140), 12, 140, 30)
}
function Layout-Dash {
  $W = [math]::Max(640, $pgDash.ClientSize.Width); $m = 16; $gap = 12; $cw = $W - 2 * $m; $half = [int](($cw - $gap) / 2)
  $y = 12
  $cDashConn.SetBounds($m, $y, $cw, 54)
  $lblDashIcon.SetBounds(16, 13, 30, 28); $lblDashPort.SetBounds(52, 15, 420, 26)
  Place-ConnRow
  $y += 54 + $gap
  $bDashHome.SetBounds($m, $y, $half, 44); $bDashArm.SetBounds(($m + $half + $gap), $y, $half, 44); $y += 44 + 10
  $bDashPause.SetBounds($m, $y, $half, 44); $bDashStop.SetBounds(($m + $half + $gap), $y, $half, 44); $y += 44 + $gap
  $cDashSkr.SetBounds($m, $y, $half, 82); $cDashEsp.SetBounds(($m + $half + $gap), $y, $half, 82)
  $lblDashSkr.SetBounds(16, 32, ($half - 32), 46); $lblDashEsp.SetBounds(16, 32, ($half - 32), 46)
  $y += 82 + $gap
  $cDashScore.SetBounds($m, $y, $cw, 64)
  $lblDashGame.SetBounds(16, 0, [int]($cw / 2), 64); $lblDashScore.SetBounds([int]($cw / 2), 0, ([int]($cw / 2) - 16), 64)
  $y += 64 + $gap
  $cDashG.SetBounds($m, $y, $cw, 160)
  $gy = 12
  foreach ($g in $script:Gauges) { $g.lbl.SetBounds(16, $gy, 120, 28); $g.g.SetBounds(140, ($gy + 9), ($cw - 140 - 110), 11); $g.val.SetBounds(($cw - 100), $gy, 84, 28); $gy += 34 }
  Layout-Chips
  $pgDash.AutoScrollMinSize = New-Object System.Drawing.Size(0, ($y + 172))
}
$pgDash.Add_Resize({ Layout-Dash })
Layout-Dash
function Dash-Connect {
  if ($script:DebugActive) { Toggle-DebugConn; Update-DashConn; return }
  Refresh-SkrPorts
  $auto = Find-SkrPort
  $script:DashAuto = $false
  if ($auto -and $script:cmbPortD.Items.Contains($auto)) { $script:cmbPortD.SelectedItem = $auto; $script:DashAuto = $true }
  Toggle-DebugConn
  Update-DashConn
}
function Update-DashConn {
  if ($script:DebugActive -and $script:SkrPort -and $script:SkrPort.IsOpen) {
    $pn = $script:SkrPort.PortName
    if ($script:DashAuto) { $pn = (T 'dash_portauto') -f $pn }
    $lblDashPort.Text = (T 'dash_port') -f $pn
    $btnDashConn.Text = (T 'dash_disconnect')
    if ($script:DashLast -and ((Get-Date) - $script:DashLast).TotalSeconds -lt 5) { Set-ChipState $chipDash (T 'dash_chip_on') $script:ClrCyan }
    elseif ($script:DashLast) { Set-ChipState $chipDash (T 'dash_chip_stale') $script:ClrMagenta }
    else { Set-ChipState $chipDash (T 'dash_chip_wait') $script:ClrBusy }
  } else {
    $lblDashPort.Text = (T 'dash_port') -f (T 'dash_noport')
    $btnDashConn.Text = (T 'dash_connect')
    Set-ChipState $chipDash (T 'dash_chip_off') $script:ClrText2
  }
  Place-ConnRow
}
function Send-DashCmd([string]$cmd) {
  if (-not $script:DebugActive -or -not $script:SkrPort -or -not $script:SkrPort.IsOpen) {
    [System.Windows.Forms.MessageBox]::Show((T 'msg_debugnotconnected'), 'Smash Makers Studio') | Out-Null; return
  }
  if ($cmd -ne 'PAUSE') { Stop-LedLoop }
  try { $script:SkrPort.WriteLine($cmd); Append-DebugLine ('> ' + $cmd) } catch {}
}
function Set-DashFault([string]$line) {
  $t = if ($line.Length -gt 48) { $line.Substring(0, 48) + '...' } else { $line }
  $chipFault.Text = (T 'dash_fault') -f $t; Layout-Chips; $chipFault.Invalidate()
}
function Set-Gauge($g, $txt) {
  $v = 0
  if (-not [int]::TryParse(([string]$txt).Trim('%'), [ref]$v)) { $g.g.Value = 0; $g.g.Invalidate(); $g.val.Text = '-'; return }
  $p = [math]::Min([math]::Max($v, 0), 100)
  $g.g.Value = $p
  if ($p -ge 80) { $g.g.Fill = $script:ClrMagenta; $g.val.Text = "$v % " + [char]0x26A0 } else { $g.g.Fill = $script:ClrCyan; $g.val.Text = "$v %" }
  $g.g.Invalidate()
}
function Update-Dash([string]$line) {
  $v = @{}
  foreach ($m in [regex]::Matches($line, '(\S+?)=(\S+)')) { $v[$m.Groups[1].Value] = $m.Groups[2].Value }
  $script:DashLast = Get-Date
  $script:DashPaused = ($v['PAUSE'] -eq '1')
  $s = (T 'dash_skrline') -f $v['MODE'], $v['ETAPE'], $v['JEU']
  if ($v['REF'] -eq '1') { $s += "`r`n" + (T 'dash_ref_ok') } else { $s += "`r`n" + (T 'dash_ref_no') }
  if ($script:DashPaused) { $s += '   ' + (T 'dash_paused') }
  $lblDashSkr.Text = $s
  if ($script:LedLoopOn -and -not $script:DashPaused -and $v['REF'] -eq '1') { Stop-LedLoop }
  if ($v.ContainsKey('ESP_C0%')) { $lblDashEsp.Text = (T 'dash_espok') + "`r`nC0 " + $v['ESP_C0%'] + ' %   C1 ' + $v['ESP_C1%'] + ' %' }
  else { $lblDashEsp.Text = (T 'dash_espno') }
  $jn = switch ([string]$v['JEU']) { '0' { 'SMASH' } '1' { 'HOCKEY' } '2' { 'STRANGE' } default { [string]$v['JEU'] } }
  $lblDashGame.Text = (T 'dash_gameline') -f $jn, $v['MODE'], $v['ETAPE']
  if ([string]$v['SCORE'] -match '^(\d+)-(\d+)$') { $lblDashScore.Text = 'J1  ' + $Matches[1] + ' ' + [char]0x2013 + ' ' + $Matches[2] + '  J2' }
  Set-Gauge $script:Gauges[0] $v['ISR_CPU%']; Set-Gauge $script:Gauges[1] $v['ESP_C0%']; Set-Gauge $script:Gauges[2] $v['ESP_C1%']
  $crc = [string]$v['LIEN_CRC']
  if ($crc -eq '0') { Set-ChipState $chipCrc (((T 'dash_crc') -f $crc) + ' ' + [char]0x2713) $script:ClrText2 } else { Set-ChipState $chipCrc (((T 'dash_crc') -f $crc) + ' ' + [char]0x26A0) $script:ClrMagenta }
  Set-ChipState $chipArm ((T 'dash_arm_cnt') -f $v['ARM_UTILISES'], $v['ARM_MANQUANTS']) $(if ([string]$v['ARM_MANQUANTS'] -match '^0?$') { $script:ClrText2 } else { $script:ClrMagenta })
  Set-ChipState $chipRej ((T 'dash_rej') -f $v['CODEURS_REJETS']) $script:ClrText2
  Layout-Chips
  Update-DashConn
}
$script:DashTimer = New-Object System.Windows.Forms.Timer
$script:DashTimer.Interval = 1000
$script:DashTimer.Add_Tick({ Update-DashConn })
$script:DashTimer.Start()


# bouton enregistrer dans l'onglet reglages
New-Btn $tR (T 'btn_save') 700 6 200 26 { Read-UiToCfg; $lblStatus.Text = (T 'status_saved'); $lblStatus.ForeColor = $script:ClrOk } | Out-Null
New-Btn $tS (T 'btn_save2') 10 130 160 28 { Read-UiToCfg; $lblStatus.Text = (T 'status_saved'); $lblStatus.ForeColor = $script:ClrOk } | Out-Null

# ---------------- barres d'onglets dessinees (pastilles arrondies, comme la maquette) ----------------
# Les titres d'onglets de Windows (cadres blancs) sont caches ; chaque barre est une rangee de boutons arrondis.
# Onglet actif : pastille encadree (la forme suffit, pas seulement la couleur).
function Update-TabStrip($tc) {
  $btns = $tc.Tag; if (-not $btns) { return }
  for ($i = 0; $i -lt $btns.Count; $i++) {
    $b = $btns[$i]
    if ($i -eq $tc.SelectedIndex) { $b.BackColor = $script:ClrCard; $b.ForeColor = $script:ClrCyan; $b.BorderColor = $script:ClrCyan }
    else { $b.BackColor = $script:ClrBg; $b.ForeColor = $script:ClrText2; $b.BorderColor = [System.Drawing.Color]::Empty }
    $b.Invalidate()
  }
}
function Build-TabStrip($tc, $strip, $font) {
  $tc.Appearance = 'FlatButtons'; $tc.SizeMode = 'Fixed'; $tc.ItemSize = New-Object System.Drawing.Size(0, 1)
  $flow = New-Object System.Windows.Forms.FlowLayoutPanel
  $flow.Dock = 'Fill'; $flow.WrapContents = $false; $flow.BackColor = $script:ClrBg
  $flow.Padding = New-Object System.Windows.Forms.Padding(0, 4, 0, 0)
  $strip.BackColor = $script:ClrBg; $strip.Controls.Add($flow)
  $btns = @()
  for ($i = 0; $i -lt $tc.TabPages.Count; $i++) {
    $b = New-Object SmashUi.RoundButton; $b.Text = $tc.TabPages[$i].Text; $b.Font = $font; $b.Radius = 8
    $w = [System.Windows.Forms.TextRenderer]::MeasureText($b.Text, $font).Width + 36
    $b.Size = New-Object System.Drawing.Size($w, ($strip.Height - 8)); $b.Margin = New-Object System.Windows.Forms.Padding(0, 0, 8, 0)
    $b.Tag = @($tc, $i); $b.Add_Click({ $this.Tag[0].SelectedIndex = [int]$this.Tag[1] })
    $flow.Controls.Add($b); $btns += $b
  }
  $tc.Tag = $btns
  Update-TabStrip $tc
  $tc.Add_SelectedIndexChanged({ Update-TabStrip $this })
}
$mainStrip = New-Object System.Windows.Forms.Panel
$mainStrip.Location = New-Object System.Drawing.Point(10, 74); $mainStrip.Size = New-Object System.Drawing.Size(1050, 46)
$form.Controls.Add($mainStrip)
Build-TabStrip $tabs $mainStrip (New-Object System.Drawing.Font('Segoe UI', 11))
$tabs.Top = 124
foreach ($pair in @(@($pgMeca, $subMeca), @($pgLedSnd, $subLed), @($pgDiag, $subDiag))) {
  $st = New-Object System.Windows.Forms.Panel; $st.Dock = 'Top'; $st.Height = 42
  $pair[0].Controls.Add($st); $pair[1].BringToFront()
  Build-TabStrip $pair[1] $st (New-Object System.Drawing.Font('Segoe UI', 10))
}
Set-Theme $form
$form.Size = New-Object System.Drawing.Size(1100, 920)
# ---------------- finitions du theme sombre : mise en page, barre de titre et barres de defilement sombres ----------------
try {
  Add-Type -Namespace SmashUi -Name Native -MemberDefinition @'
[DllImport("uxtheme.dll", CharSet = CharSet.Unicode)] public static extern int SetWindowTheme(IntPtr hWnd, string app, string idList);
[DllImport("dwmapi.dll")] public static extern int DwmSetWindowAttribute(IntPtr hwnd, int attr, ref int val, int size);
'@
} catch {}
function Set-DarkNative($root) {
  foreach ($x in $root.Controls) {
    $n = $x.GetType().Name
    if ($n -eq 'TextBox' -or $n -eq 'RichTextBox' -or $n -eq 'ListBox' -or $n -eq 'TabPage' -or ($n -eq 'Panel' -and $x.AutoScroll)) {
      try { [void][SmashUi.Native]::SetWindowTheme($x.Handle, 'DarkMode_Explorer', $null) } catch {}
    }
    if ($x.Controls.Count -gt 0 -and $n -ne 'NumericUpDown') { Set-DarkNative $x }
  }
}
# Cache le cadre clair que Windows dessine autour des pages d'onglets (on ne garde que les titres et la page).
function Set-TabRegion($tc) {
  # titres caches : on ne garde que la page (le cadre clair de Windows reste hors de la zone visible)
  if (-not $tc -or -not $tc.IsHandleCreated) { return }
  try { $tc.Region = New-Object System.Drawing.Region($tc.DisplayRectangle) } catch {}
  return
  try {
    $hdr = $tc.GetTabRect(0); $d = $tc.DisplayRectangle
    $rg = New-Object System.Drawing.Region((New-Object System.Drawing.Rectangle(0, 0, $tc.Width, $hdr.Bottom)))
    $rg.Union($d); $tc.Region = $rg
  } catch {}
}
# Mise en page : les onglets prennent toute la largeur, la zone du bas (etat, erreurs, journal, carte SD) reste collee en bas.
function Layout-Main {
  $w = $form.ClientSize.Width; $h = $form.ClientSize.Height
  if ($w -lt 400 -or $h -lt 300) { return }
  $hdr.Width = $w
  $mainStrip.SetBounds(10, 74, ($w - 20), 46)
  $tabs.Top = 124
  $tabs.Width = $w - 20
  if ($script:ConsoleBig) { $tabs.Height = [math]::Max(200, $h - $tabs.Top - 8); return }
  $sdY = $h - 36
  foreach ($c in @($cmbSd, $btnSdRefresh, $btnCopy, $btnSdOutdir, $btnSdInstall, $btnSdEject)) { if ($c) { $c.Top = $sdY } }
  if ($lblSd) { $lblSd.Top = $sdY + 5 }
  $txtLog.SetBounds(10, ($sdY - 106), ($w - 20), 100)
  $lstErr.SetBounds(10, ($txtLog.Top - 60), ($w - 20), 54)
  $lblErr.Top = $lstErr.Top - 20
  if ($btnRep) { $btnRep.Top = $lblErr.Top - 4; $btnRep.Left = $w - 10 - $btnRep.Width }
  $lblStatus.SetBounds(10, ($lblErr.Top - 26), ($w - 20), 24)
  $tabs.Height = [math]::Max(200, $lblStatus.Top - 4 - $tabs.Top)
}
foreach ($c in @($cmbSd, $btnSdRefresh, $btnCopy, $btnSdOutdir, $btnSdInstall, $btnSdEject, $lblSd, $txtLog, $lstErr, $lblErr, $btnRep, $lblStatus, $tabs, $hdr)) { if ($c) { $c.Anchor = 'Top,Left' } }
$form.Add_Resize({ Layout-Main; foreach ($tc in @($tabs, $subMeca, $subLed, $subDiag)) { Set-TabRegion $tc } })
foreach ($tc in @($tabs, $subMeca, $subLed, $subDiag)) { $tc.Add_Resize({ Set-TabRegion $this }); $tc.Add_SelectedIndexChanged({ Set-TabRegion $this }) }
$form.Add_Shown({
  try { $one = 1; [void][SmashUi.Native]::DwmSetWindowAttribute($form.Handle, 20, [ref]$one, 4) } catch {}
  Layout-Main
  Set-DarkNative $form
  foreach ($tc in @($tabs, $subMeca, $subLed, $subDiag)) { Set-TabRegion $tc }
})
$form.Add_Shown({
  $form.Activate()
  Fit-DebugConsole
  if (-not (Resolve-Pio)) {
    $r = [System.Windows.Forms.MessageBox]::Show((T 'ask_first'), 'Smash Makers Studio', 'YesNo', 'Question')
    if ($r -eq 'Yes') { Install-Pio }
  }
})
$form.Add_FormClosing({ Read-UiToCfg; try { $script:DashTimer.Stop() } catch {}; try { Stop-LedLoop } catch {}; try { if ($script:DebugTimer) { $script:DebugTimer.Stop() } } catch {}; try { if ($script:CalTimer) { $script:CalTimer.Stop() }; if ($script:CalActive -and $script:SkrPort -and $script:SkrPort.IsOpen) { $script:SkrPort.WriteLine('ENC 0'); $script:SkrPort.WriteLine('RESUME') } } catch {}; try { Close-SkrPort } catch {} })
[void]$form.ShowDialog()
if ($script:Restart) {
  Start-Process -FilePath 'powershell.exe' -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-STA','-WindowStyle','Hidden','-File',('"{0}"' -f $PSCommandPath)
}
