// _ZSTD_ldm_skipSequences @ 0x100515924
__int64 *__fastcall ZSTD_ldm_skipSequences(__int64 *result, unsigned __int64 a2, unsigned int a3)
{
  unsigned __int64 v3; // x9
  unsigned __int64 v4; // x10
  __int64 v5; // x11
  unsigned __int64 v6; // x8
  __int64 v7; // x11
  __int64 v8; // x10
  __int64 v9; // x12
  __int64 v10; // x13
  unsigned __int64 v11; // x15
  unsigned __int64 v12; // x14
  unsigned __int64 v13; // x15

  if ( a2 )
  {
    v3 = result[3];
    v4 = result[1];
    if ( v4 <= v3 )
      v5 = result[3];
    else
      v5 = result[1];
    v6 = v4 + 1;
    v7 = -v5;
    v8 = 12 * v4;
    while ( v7 + v6 != 1 )
    {
      v9 = *result;
      v10 = *result + v8;
      v11 = *(unsigned int *)(v10 + 4);
      v12 = a2 - v11;
      if ( a2 <= v11 )
      {
        *(_DWORD *)(v10 + 4) = v11 - a2;
        return result;
      }
      *(_DWORD *)(v10 + 4) = 0;
      v13 = *(unsigned int *)(v10 + 8);
      a2 = v12 - v13;
      if ( v12 < v13 )
      {
        *(_DWORD *)(v9 + v8 + 8) = v13 - v12;
        if ( (int)v13 - (int)v12 < a3 )
        {
          if ( v6 < v3 )
            *(_DWORD *)(v9 + v8 + 16) += v13 - v12;
          result[1] = v6;
        }
        return result;
      }
      *(_DWORD *)(v10 + 8) = 0;
      result[1] = v6++;
      v8 += 12;
      if ( v12 == v13 )
        return result;
    }
  }
  return result;
}
