$target = 'C:\Users\Cisco He\AppData\Local\Claude-3p\configLibrary\00000000-0000-4000-8000-000000157210.json'

# 先备份
Copy-Item $target "$target.bak2_$(Get-Date -Format 'yyyyMMdd_HHmmss')" -Force

$profile = @{
    coworkEgressAllowedHosts = @('*')
    disableDeploymentModeChooser = $true
    inferenceGatewayApiKey = 'sk-sSnq2E3nepUsZT3WXrHpXfMJXoycU5mGfqgtPxCP9xJ31VdT'
    inferenceGatewayAuthScheme = 'bearer'
    inferenceGatewayBaseUrl = 'http://127.0.0.1:18123'
    inferenceGatewayHeaders = '["anthropic-beta: context-1m-2025-08-07"]'
    inferenceModels = @(
        @{ name = 'claude-fable-5[1m]'; supports1m = $true },
        'claude-haiku-4-5',
        @{ name = 'claude-opus-5[1m]'; supports1m = $true },
        @{ name = 'claude-sonnet-5[1m]'; supports1m = $true }
    )
    inferenceProvider = 'gateway'
}

$json = $profile | ConvertTo-Json -Depth 5
[System.IO.File]::WriteAllText($target, $json, [System.Text.UTF8Encoding]::new($false))
Write-Output '=== written ==='
Write-Output $json
