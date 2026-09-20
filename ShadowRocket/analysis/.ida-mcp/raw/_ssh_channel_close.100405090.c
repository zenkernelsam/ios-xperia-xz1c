// _ssh_channel_close @ 0x100405090
__int64 __fastcall ssh_channel_close(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int16 a10,
        char a11,
        char a12,
        unsigned int a13)
{
  __int64 v15; // x0
  __int64 v16; // x19
  int v17; // w8
  __int64 result; // x0
  __int64 v19; // x9
  void *v20; // x0
  char v21; // [xsp+Bh] [xbp-25h] BYREF
  unsigned int v22; // [xsp+Ch] [xbp-24h]

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v15 = sub_100404A0C(a1, a2);
  if ( !v15 )
    return 4294967288LL;
  v16 = v15;
  v17 = *(_DWORD *)(v15 + 32);
  if ( (v17 & 8) == 0 )
  {
    v21 = 97;
    v22 = bswap32(*(_DWORD *)(v15 + 4));
    result = sub_100401CA4(a1, &v21, 5);
    if ( (_DWORD)result )
      return result;
    v17 = *(_DWORD *)(v16 + 32) | 8;
    *(_DWORD *)(v16 + 32) = v17;
  }
  if ( (v17 & 1) != 0 )
  {
    *(_DWORD *)(v16 + 32) = v17 & 0xFFFFFFFE;
    v19 = *(_QWORD *)(a1 + 198816);
    if ( v19 )
      *(_QWORD *)(a1 + 198816) = v19 - 1;
  }
  sub_100404594(a1 + 198776, a2);
  v20 = *(void **)(v16 + 48);
  if ( v20 )
    free(v20);
  free((void *)v16);
  return 0;
}
