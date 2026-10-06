@echo off
cd /d "C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\Benchmark\ClientBench"
python -m pytest tests -q > pytest-r12.log 2>&1
echo EXITCODE=%ERRORLEVEL% >> pytest-r12.log
