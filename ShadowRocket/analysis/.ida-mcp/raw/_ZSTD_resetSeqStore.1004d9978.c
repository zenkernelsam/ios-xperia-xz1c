// _ZSTD_resetSeqStore @ 0x1004d9978
__int64 __fastcall ZSTD_resetSeqStore(__int64 result)
{
  *(_QWORD *)(result + 24) = *(_QWORD *)(result + 16);
  *(_QWORD *)(result + 8) = *(_QWORD *)result;
  *(_DWORD *)(result + 72) = 0;
  return result;
}
