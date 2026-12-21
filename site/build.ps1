# Puts the download page together in build\site: the page, the panel, the demos
# and the zip, all from the current Release builds (build and build-dsp).
# Publish it afterwards with the command it prints.
$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $root 'build\site'
$render = Join-Path $root 'build-dsp\dsp\Release\junomos_render.exe'
$snapshot = Join-Path $root 'build\plugin\Release\JunoMos_snapshot.exe'
$plugin = Join-Path $root 'build\plugin\JunoMos_artefacts\Release\VST3\JunoMos.vst3'
$zipName = 'JunoMos-win64-vst3.zip'

Remove-Item -Recurse -Force $out -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force (Join-Path $out 'audio') | Out-Null

# The zip: the plugin's folder and the note on how to install it.
$zip = Join-Path $out $zipName
Compress-Archive -Path $plugin, (Join-Path $PSScriptRoot 'README.txt') -DestinationPath $zip

# The panel, with a preset that shows something. AVIF: a tenth of the PNG's
# size, and with colour at full resolution its glowing lines stay sharp.
$panel = Join-Path $root 'build\panel.png'
& $snapshot $panel 2 --load 'PWM Pad' arpOn=1 arpClock=4 --play 48,55,60,64 | Out-Null

& ffmpeg -hide_banner -loglevel error -y -i $panel -c:v libaom-av1 -still-picture 1 -crf 18 -cpu-used 4 -pix_fmt yuv444p (Join-Path $out 'panel.avif')

# The picture a chat shows for the link, 1200 by 630: the top two rows of
# the panel (1064 pixels at scale 2; the extras row would not fit) under its
# name, in the panel's own typeface.
Push-Location $PSScriptRoot
& ffmpeg -hide_banner -loglevel error -y -f lavfi -i 'color=c=0x1a1c1d:s=1200x630' -i $panel `
    -filter_complex ("[1:v]crop=iw:1064:0:0,scale=1112:-1[p];[0:v][p]overlay=44:150[a];" +
                     "[a]drawtext=fontfile=../plugin/fonts/Lexend-SemiBold.ttf:text='JunoMos':fontcolor=0xeceee9:fontsize=68:x=44:y=42," +
                     "drawtext=fontfile=../plugin/fonts/Lexend-SemiBold.ttf:text='POLYPHONIC SYNTHESIZER':fontcolor=0xa3a5ad:fontsize=22:x=w-tw-44:y=76") `
    -frames:v 1 -q:v 3 (Join-Path $out 'og.jpg')
Pop-Location

Copy-Item (Join-Path $PSScriptRoot 'favicon.svg'), (Join-Path $PSScriptRoot 'grain.webp') $out

# A demo: rendered by the engine, then brought to the same average level
# (-20 dB, with the peak kept under -1 dB) and packed.
function Add-Demo ([string] $name, [string[]] $arguments)
{
    $wav = Join-Path $out "audio\$name.wav"
    & $render --out $wav @arguments | Out-Null

    $levels = (& ffmpeg -hide_banner -nostats -i $wav -af volumedetect -f null NUL 2>&1 | Out-String)
    $mean = [double] ([regex]::Match($levels, 'mean_volume: (-?[\d.]+) dB').Groups[1].Value)
    $peak = [double] ([regex]::Match($levels, 'max_volume: (-?[\d.]+) dB').Groups[1].Value)
    $gain = [Math]::Min(-20.0 - $mean, -1.0 - $peak)
    $gainText = $gain.ToString('0.00', [Globalization.CultureInfo]::InvariantCulture)

    & ffmpeg -hide_banner -loglevel error -y -i $wav -af "volume=${gainText}dB" -b:a 160k (Join-Path $out "audio\$name.mp3")
    Remove-Item $wav
}

$chord = '48,55,60,64,67'
Add-Demo 'strings' @('--preset', '2', '--notes', $chord, '--seconds', '6.5', '--hold', '4')
Add-Demo 'pwm-pad' @('--preset', '3', '--notes', $chord, '--seconds', '7.5', '--hold', '5')
Add-Demo 'brass' @('--preset', '7', '--notes', '53,57,60,65', '--seconds', '3.5', '--hold', '2')
Add-Demo 'slow-sweep' @('--preset', '5', '--notes', $chord, '--seconds', '8', '--hold', '5.5')
Add-Demo 'sub-bass' @('--preset', '12', '--notes', '48,55,58,60', '--seconds', '5', '--hold', '4.36',
                      '--tempo', '110', '--set', 'arp=1', '--set', 'arpmode=1', '--set', 'arpclock=2', '--set', 'arpgate=7')
Add-Demo 'pluck' @('--preset', '11', '--notes', '48,55,60,64', '--seconds', '5', '--hold', '4',
                   '--tempo', '120', '--set', 'arp=1', '--set', 'arprange=2', '--set', 'arpclock=4')

# The page, with the size and the date of this build filled in.
$culture = [Globalization.CultureInfo]::InvariantCulture
$size = ((Get-Item $zip).Length / 1MB).ToString('0.0', $culture) + ' MB'
$date = (Get-Item (Join-Path $plugin 'Contents\x86_64-win\JunoMos.vst3')).LastWriteTime.ToString('d MMMM yyyy', $culture)
$page = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'index.html'))
[IO.File]::WriteAllText((Join-Path $out 'index.html'), $page.Replace('{{size}}', $size).Replace('{{date}}', $date))

Get-ChildItem -Recurse -File $out | ForEach-Object { '{0,9:N0}  {1}' -f $_.Length, $_.FullName.Substring($out.Length + 1) }
"`nPublish: node C:/Projects/MosDeploy/scripts/scratch-publish.mjs update junomos $out"
