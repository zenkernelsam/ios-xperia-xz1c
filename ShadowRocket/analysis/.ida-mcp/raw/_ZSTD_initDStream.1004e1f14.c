// _ZSTD_initDStream @ 0x1004e1f14
__int64 __fastcall ZSTD_initDStream(__int64 a1)
{
  __int64 v2; // x20

  v2 = a1 + 28672;
  *(_DWORD *)(a1 + 30236) = 0;
  *(_DWORD *)(a1 + 30316) = 0;
  *(_DWORD *)(a1 + 30176) = 1;
  ZSTD_freeDDict(*(void **)(a1 + 30184));
  *(_OWORD *)(a1 + 30184) = 0u;
  *(_DWORD *)(v2 + 1536) = 0;
  if ( *(_DWORD *)(v2 + 1432) )
    return 1;
  else
    return 5;
}
