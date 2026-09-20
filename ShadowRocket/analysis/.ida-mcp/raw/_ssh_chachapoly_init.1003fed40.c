// _ssh_chachapoly_init @ 0x1003fed40
void *__fastcall ssh_chachapoly_init(_DWORD *a1, __int64 a2)
{
  void *v4; // x0
  __int64 v5; // x3
  __int64 v6; // x4
  __int64 v7; // x5
  __int64 v8; // x6
  __int64 v9; // x7
  void *v10; // x19
  __int64 v12; // [xsp+0h] [xbp-20h]
  __int64 v13; // [xsp+8h] [xbp-18h]
  __int64 v14; // [xsp+10h] [xbp-10h]
  __int64 v15; // [xsp+18h] [xbp-8h]

  if ( !a1 )
    return 0;
  v4 = calloc(1u, 0x80u);
  v10 = v4;
  if ( v4 && (unsigned int)ssh_chachapoly_init_raw((__int64)v4, a1, a2, v5, v6, v7, v8, v9, v12, v13, v14, v15) )
  {
    free(v10);
    return 0;
  }
  return v10;
}
