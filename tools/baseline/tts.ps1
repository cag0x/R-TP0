# Speaks a script (voice <TAB> line per row) into a 16 kHz mono WAV with Windows' built-in voices (System.Speech).
#   powershell.exe -File tts.ps1 <script.tsv> <out.wav>
param([string]$Script, [string]$Out)
Add-Type -AssemblyName System.Speech
$synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
$format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(16000, 'Sixteen', 'Mono')
$synth.SetOutputToWaveFile($Out, $format)
$prompt = New-Object System.Speech.Synthesis.PromptBuilder
$prompt.AppendBreak([TimeSpan]::FromMilliseconds(1000))
foreach ($row in Get-Content -Encoding UTF8 $Script) {
    $voice, $text = $row -split "`t", 2
    $prompt.StartVoice("Microsoft $voice Desktop")
    $prompt.AppendText($text)
    $prompt.EndVoice()
    $prompt.AppendBreak([TimeSpan]::FromMilliseconds(800))
}
$prompt.AppendBreak([TimeSpan]::FromMilliseconds(1000))
$synth.Speak($prompt)
$synth.Dispose()
