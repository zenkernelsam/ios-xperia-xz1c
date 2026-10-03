# 通过本地代理测试 AnyRouter（模拟 Claude Desktop 请求）
try {
    $body = '{"model":"claude-haiku-4-5","max_tokens":1,"messages":[{"role":"user","content":"hi"}]}'
    $r = Invoke-WebRequest -Uri 'http://127.0.0.1:18123/v1/messages' -Method Post -Headers @{
        'x-api-key' = 'sk-sSnq2E3nepUsZT3WXrHpXfMJXoycU5mGfqgtPxCP9xJ31VdT'
        'anthropic-version' = '2023-06-01'
        'Content-Type' = 'application/json'
    } -Body $body -UseBasicParsing -TimeoutSec 60
    Write-Output ('HTTP ' + [int]$r.StatusCode)
    Write-Output $r.Content
} catch {
    Write-Output ('ERR: ' + $_.Exception.Message)
    Write-Output ('DETAIL: ' + $_.ErrorDetails.Message)
}
