@echo off
cd /d "C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\Benchmark\ClientBench"
python run-capped.py python -m pytest tests -q > pytest-r17.log 2>&1
echo EXITCODE=%ERRORLEVEL% >> pytest-r17.log
