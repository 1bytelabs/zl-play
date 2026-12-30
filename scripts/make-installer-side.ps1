# Lateral do instalador (mesmo desenho do gerar.py do padrao ZL), sem depender de Python.
param([string]$Versao='0.2.18')
Add-Type -AssemblyName System.Drawing
$dir=Join-Path (Split-Path $PSScriptRoot -Parent) 'native-ui'
$textos=@{pt=@('Suas multitracks','prontas para o palco.','versão');en=@('Your multitracks,','ready for the stage.','version');es=@('Tus multitracks','listas para el escenario.','versión')}
foreach($lang in $textos.Keys){
    $b=New-Object System.Drawing.Bitmap(440,860,[System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g=[System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'; $g.InterpolationMode='HighQualityBicubic'
    $fim=[System.Drawing.Color]::FromArgb(11,17,43); $g.Clear($fim)
    $path=New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddEllipse((88-572),-774,1144,1548)
    $br=New-Object System.Drawing.Drawing2D.PathGradientBrush($path); $br.CenterPoint=New-Object System.Drawing.PointF(88,0)
    $blend=New-Object System.Drawing.Drawing2D.ColorBlend(3)
    $blend.Colors=[System.Drawing.Color[]]@($fim,[System.Drawing.Color]::FromArgb(33,50,130),[System.Drawing.Color]::FromArgb(77,111,204))
    $blend.Positions=[single[]]@(0,0.45,1); $br.InterpolationColors=$blend; $g.FillPath($br,$path)
    $logo=[System.Drawing.Image]::FromFile((Join-Path $dir 'icon.png'))
    $g.DrawImage($logo,116,216,208,208); $logo.Dispose()
    $sf=New-Object System.Drawing.StringFormat; $sf.Alignment='Center'
    function Linha($t,$nome,$px,$y,$cor){ $f=New-Object System.Drawing.Font($nome,$px,[System.Drawing.FontStyle]::Regular,[System.Drawing.GraphicsUnit]::Pixel); $s=New-Object System.Drawing.SolidBrush($cor); $g.DrawString($t,$f,$s,(New-Object System.Drawing.RectangleF(0,$y,440,($px*2))),$sf); $f.Dispose(); $s.Dispose() }
    Linha 'ZL Play' 'Segoe UI Black' 48 446 ([System.Drawing.Color]::White)
    $claro=[System.Drawing.Color]::FromArgb(222,216,255)
    Linha $textos[$lang][0] 'Segoe UI' 24 528 $claro
    Linha $textos[$lang][1] 'Segoe UI' 24 564 $claro
    Linha "1Byte Labs · $($textos[$lang][2]) $Versao" 'Segoe UI' 22 680 ([System.Drawing.Color]::FromArgb(190,180,235))
    $g.Dispose(); $b.Save((Join-Path $dir "installer\side_$lang.bmp"),[System.Drawing.Imaging.ImageFormat]::Bmp); $b.Dispose()
}