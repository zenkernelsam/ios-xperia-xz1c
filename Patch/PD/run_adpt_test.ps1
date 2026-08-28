Set-Location "D:\Desktop\Patch\Patch\PD"
Write-Host "=== B5: ADPT Isolation Test ==="
python test_adpt_isolation.py 2>&1 | Tee-Object -FilePath "D:\Desktop\Patch\Patch\PD\adpt_result.txt"
Write-Host ""
Write-Host "=== Done - result saved to adpt_result.txt ==="
Write-Host "Window will stay open. Press Enter to close..."
Read-Host
