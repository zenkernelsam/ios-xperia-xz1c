// _BrotliTransformDictionaryWord @ 0x10020e390
__int64 __fastcall BrotliTransformDictionaryWord(__int64 a1, char *a2, int a3, _QWORD *a4, int a5)
{
  __int64 v5; // x8
  __int64 v6; // x9
  unsigned __int8 *v7; // x10
  __int64 v8; // x13
  unsigned int v9; // w11
  __int64 v10; // x10
  int v11; // w12
  __int64 v12; // x8
  __int64 v13; // x13
  __int64 v14; // x12
  __int64 v15; // x12
  __int64 v16; // x8
  char v17; // t1
  unsigned __int8 *v18; // x11
  unsigned int v19; // w12
  unsigned __int8 *v20; // x11
  unsigned int v21; // w14
  unsigned int v22; // w14
  bool v23; // vf
  int v24; // w11
  __int64 v25; // x12
  char *v26; // x8
  char v27; // t1

  v6 = a4[1];
  v5 = a4[2];
  v7 = (unsigned __int8 *)(a4[4] + 3LL * a5);
  v8 = *(unsigned __int16 *)(v5 + 2LL * *v7);
  v9 = v7[1];
  v10 = *(unsigned __int16 *)(v5 + 2LL * v7[2]);
  v11 = *(unsigned __int8 *)(v6 + v8);
  if ( *(_BYTE *)(v6 + v8) )
  {
    v12 = 0;
    v13 = v8 + v6 + 1;
    do
    {
      *(_BYTE *)(a1 + v12) = *(_BYTE *)(v13 + v12);
      ++v12;
    }
    while ( v11 != (_DWORD)v12 );
  }
  else
  {
    v12 = 0;
  }
  if ( v9 > 9 )
  {
    if ( v9 - 12 <= 8 )
    {
      v14 = v9 - 11;
      a2 += v14;
      a3 -= v14;
    }
  }
  else
  {
    a3 -= v9;
  }
  if ( a3 >= 1 )
  {
    v15 = (unsigned int)v12;
    v16 = (unsigned int)a3;
    do
    {
      v17 = *a2++;
      *(_BYTE *)(a1 + v15++) = v17;
      --v16;
    }
    while ( v16 );
    v12 = v15;
  }
  if ( v9 == 11 )
  {
    if ( a3 >= 1 )
    {
      v20 = (unsigned __int8 *)(a1 - a3 + (int)v12);
      do
      {
        v21 = *v20;
        if ( v21 > 0xBF )
        {
          if ( v21 > 0xDF )
          {
            v20[2] ^= 5u;
            v22 = 3;
          }
          else
          {
            v20[1] ^= 0x20u;
            v22 = 2;
          }
        }
        else
        {
          if ( v21 - 97 <= 0x19 )
            *v20 = v21 & 0x5F;
          v22 = 1;
        }
        v20 += v22;
        v23 = __OFSUB__(a3, v22);
        a3 -= v22;
      }
      while ( !((a3 < 0) ^ v23 | (a3 == 0)) );
    }
  }
  else if ( v9 == 10 )
  {
    v18 = (unsigned __int8 *)(a1 - a3 + (int)v12);
    v19 = *v18;
    if ( v19 > 0xBF )
    {
      if ( v19 > 0xDF )
        v18[2] ^= 5u;
      else
        v18[1] ^= 0x20u;
    }
    else if ( v19 - 97 <= 0x19 )
    {
      *v18 = v19 & 0x5F;
    }
  }
  v24 = *(unsigned __int8 *)(v6 + v10);
  if ( *(_BYTE *)(v6 + v10) )
  {
    v25 = (unsigned int)v12;
    v26 = (char *)(v10 + v6 + 1);
    do
    {
      v27 = *v26++;
      *(_BYTE *)(a1 + v25++) = v27;
      --v24;
    }
    while ( v24 );
    return v25;
  }
  return v12;
}
