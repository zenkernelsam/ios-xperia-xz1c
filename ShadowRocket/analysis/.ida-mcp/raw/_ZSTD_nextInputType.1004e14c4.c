// _ZSTD_nextInputType @ 0x1004e14c4
__int64 __fastcall ZSTD_nextInputType(__int64 a1)
{
  unsigned int v1; // w8

  v1 = *(_DWORD *)(a1 + 29996) - 2;
  if ( v1 > 5 )
    return 0;
  else
    return dword_100675468[v1];
}
