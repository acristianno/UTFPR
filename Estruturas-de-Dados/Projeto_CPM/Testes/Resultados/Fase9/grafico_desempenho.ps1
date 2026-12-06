param([string]$csv, [string]$png)
Add-Type -AssemblyName System.Windows.Forms.DataVisualization
Add-Type -AssemblyName System.Drawing
$cc = [char]0x00E7; $at = [char]0x00E3
$dados = Import-Csv $csv
$ch = New-Object System.Windows.Forms.DataVisualization.Charting.Chart
$ch.Width = 1000; $ch.Height = 620; $ch.BackColor = [System.Drawing.Color]::White
$area = New-Object System.Windows.Forms.DataVisualization.Charting.ChartArea "a"
$fonte = New-Object System.Drawing.Font("Segoe UI", 11)
$area.AxisX.Title = "Quantidade de tarefas (V)"
$area.AxisY.Title = "Tempo de execu" + $cc + $at + "o (ms)"
$area.AxisX.TitleFont = $fonte; $area.AxisY.TitleFont = $fonte
$area.AxisX.Minimum = 0; $area.AxisX.Maximum = 100000; $area.AxisX.Interval = 10000
$area.AxisY.Minimum = 0
$area.AxisX.LabelStyle.Format = "N0"; $area.AxisY.LabelStyle.Format = "N0"
$area.AxisX.LabelStyle.Font = $fonte; $area.AxisY.LabelStyle.Font = $fonte
$cinza = [System.Drawing.Color]::FromArgb(225, 225, 225)
$area.AxisX.MajorGrid.LineColor = $cinza; $area.AxisY.MajorGrid.LineColor = $cinza
$ch.ChartAreas.Add($area)
$t = New-Object System.Windows.Forms.DataVisualization.Charting.Title
$t.Text = "Tempo de execu" + $cc + $at + "o do Kahn e CPM"
$t.Font = New-Object System.Drawing.Font("Segoe UI", 15, [System.Drawing.FontStyle]::Bold)
$ch.Titles.Add($t)
$t2 = New-Object System.Windows.Forms.DataVisualization.Charting.Title
$t2.Text = "Mediana de 5 repeti" + $cc + [char]0x00F5 + "es; DAG gerado com E " + [char]0x2248 + " 3V; GCC 14.2 -O2, Windows 11"
$t2.Font = New-Object System.Drawing.Font("Segoe UI", 10); $t2.ForeColor = [System.Drawing.Color]::DimGray
$ch.Titles.Add($t2)
$lg = New-Object System.Windows.Forms.DataVisualization.Charting.Legend "l"
$lg.Docking = "Top"; $lg.Alignment = "Center"; $lg.Font = $fonte
$ch.Legends.Add($lg)
$series = @(
  @("Kahn", "kahn_ms", [System.Drawing.Color]::FromArgb(31, 119, 180), "Circle"),
  @("CPM", "cpm_ms", [System.Drawing.Color]::FromArgb(230, 120, 20), "Square"),
  @("Kahn + CPM", "total_ms", [System.Drawing.Color]::FromArgb(40, 140, 60), "Diamond"))
foreach ($s in $series) {
  $se = New-Object System.Windows.Forms.DataVisualization.Charting.Series $s[0]
  $se.ChartType = "Line"; $se.BorderWidth = 3; $se.Color = $s[2]
  $se.MarkerStyle = $s[3]; $se.MarkerSize = 10; $se.Legend = "l"
  $se.IsXValueIndexed = $false
  foreach ($r in $dados) {
    $se.Points.AddXY([double]$r.vertices, [double]::Parse($r.($s[1]), [Globalization.CultureInfo]::InvariantCulture)) | Out-Null
  }
  $ch.Series.Add($se)
}
$ch.SaveImage($png, "Png")
"gravado: $png"
