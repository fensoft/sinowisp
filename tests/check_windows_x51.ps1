Add-Type -AssemblyName System.Runtime.WindowsRuntime
Add-Type -AssemblyName System.Windows.Forms
function Await-LampOperation($Operation, $ResultType) {
    $method=[System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
        $_.Name -eq 'AsTask' -and $_.IsGenericMethod -and $_.GetParameters().Count -eq 1 -and
        $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'
    } | Select-Object -First 1
    $task=$method.MakeGenericMethod($ResultType).Invoke($null,@($Operation))
    $deadline=[DateTime]::UtcNow.AddSeconds(12)
    while(-not $task.IsCompleted -and [DateTime]::UtcNow -lt $deadline) {
        [System.Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 50
    }
    if(-not $task.IsCompleted){throw "Timeout opening $ResultType"}
    if($task.IsFaulted){throw $task.Exception}
    return $task.Result
}
$selector=[Windows.Devices.Lights.LampArray,Windows.Devices.Lights,ContentType=WindowsRuntime]::GetDeviceSelector()
$devices=Await-LampOperation ([Windows.Devices.Enumeration.DeviceInformation,Windows.Devices.Enumeration,ContentType=WindowsRuntime]::FindAllAsync($selector)) ([Windows.Devices.Enumeration.DeviceInformationCollection,Windows.Devices.Enumeration,ContentType=WindowsRuntime])
$found=$false
foreach($device in $devices) {
    if($device.Id -notmatch 'vid_258a&pid_0016'){continue}
    $found=$true
    Write-Output "Windows enumerated: $($device.Name)"
    $lamp=Await-LampOperation ([Windows.Devices.Lights.LampArray]::FromIdAsync($device.Id)) ([Windows.Devices.Lights.LampArray])
    if(-not $lamp){throw 'Windows returned no LampArray'}
    [PSCustomObject]@{Name=$device.Name;LampCount=$lamp.LampCount;Connected=$lamp.IsConnected;Enabled=$lamp.IsEnabled;Available=$lamp.IsAvailable;Kind=$lamp.LampArrayKind} | ConvertTo-Json
    if($lamp.LampCount -ne 87){throw 'Unexpected lamp count'}
    for($i=0;$i -lt 87;$i++){
        $info=$lamp.GetLampInfo($i)
        if($info.Index -ne $i -or $info.RedLevelCount -ne 255 -or $info.GreenLevelCount -ne 255 -or
           $info.BlueLevelCount -ne 255 -or $info.GainLevelCount -ne 255){throw "Invalid RGB capabilities for lamp $i"}
    }
    Write-Output 'PASS Windows LampArray object and all 87 lamp attributes'
}
if(-not $found){throw 'X51 LampArray not enumerated by Windows'}
