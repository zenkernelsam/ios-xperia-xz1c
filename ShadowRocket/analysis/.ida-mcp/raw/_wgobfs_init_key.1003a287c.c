// _wgobfs_init_key @ 0x1003a287c
__int64 __fastcall wgobfs_init_key(__int64 result, _OWORD *a2)
{
  __int128 *v3; // x20
  size_t v4; // x0
  size_t v5; // x21
  __int128 v6; // q0
  unsigned int v7; // w22
  unsigned int v8; // w23
  __int64 v9; // x24
  size_t v10; // x2

  if ( result )
  {
    v3 = (__int128 *)result;
    v4 = strlen((const char *)result);
    if ( v4 )
    {
      v5 = v4;
      if ( v4 <= 0x1F )
      {
        v7 = 0;
        v8 = 32;
        do
        {
          v9 = v5 + v7;
          if ( (unsigned __int64)v9 <= 0x20 )
            v10 = v5;
          else
            v10 = v8;
          memcpy((char *)a2 + v7, v3, v10);
          v8 -= v5;
          v7 += v5;
        }
        while ( v9 < 32 );
        return 1;
      }
      v6 = *v3;
      a2[1] = v3[1];
    }
    else
    {
      v6 = 0u;
      a2[1] = 0u;
    }
    *a2 = v6;
    return 1;
  }
  return result;
}
