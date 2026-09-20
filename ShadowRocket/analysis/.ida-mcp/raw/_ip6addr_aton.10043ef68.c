// _ip6addr_aton @ 0x10043ef68
__int64 __fastcall ip6addr_aton(char *a1, int8x16_t *a2)
{
  char *v3; // x20
  int v4; // w23
  char *i; // x8
  __int64 v6; // x9
  int v7; // w24
  unsigned int v8; // w21
  int v9; // w28
  __int64 v10; // x25
  int v11; // w26
  __darwin_ct_rune_t v12; // w0
  int v13; // w8
  int v14; // w9
  __int64 v15; // x8
  __uint32_t v16; // w0
  int v17; // w8
  int v18; // w0
  int v19; // w8
  int v21; // w8
  char *v22; // x20
  int v23; // t1
  __int64 v24; // x0
  int v25; // w8
  __int8 v26; // w8
  unsigned int v27; // [xsp+Ch] [xbp-54h] BYREF

  v3 = a1;
  v4 = 8;
  for ( i = a1; ; ++i )
  {
    v6 = (unsigned __int8)*i;
    if ( (_DWORD)v6 == 58 )
    {
      --v4;
      continue;
    }
    if ( !*i )
      goto LABEL_9;
    if ( (_DWORD)v6 == 46 )
      break;
    if ( (_DefaultRuneLocale.__runetype[v6] & 0x10000) == 0 )
    {
LABEL_9:
      v7 = 0;
      goto LABEL_13;
    }
  }
  if ( v4 != 5 && v4 != 2 )
    return 0;
  --v4;
  v7 = 1;
LABEL_13:
  v8 = 0;
  v9 = 0;
  v10 = 0;
  while ( 2 )
  {
    v11 = *v3;
    if ( v11 != 58 )
    {
      v12 = (unsigned __int8)*v3;
      if ( !*v3 || (_DefaultRuneLocale.__runetype[(unsigned __int8)*v3] & 0x10000) == 0 )
      {
        if ( a2 )
        {
          if ( (v8 & 1) != 0 )
            v21 = a2->i32[(unsigned int)v10] | v9;
          else
            v21 = v9 << 16;
          a2->i32[(unsigned int)v10] = v21;
          goto LABEL_60;
        }
        return v8 == 7;
      }
      if ( (unsigned int)(v12 - 48) > 9 )
      {
        if ( v11 < 0 )
          v16 = __maskrune(v12, 0x1000u);
        else
          v16 = _DefaultRuneLocale.__runetype[(unsigned __int8)*v3] & 0x1000;
        if ( v16 )
          v19 = -97;
        else
          v19 = -65;
        v13 = v11 + v19 + 10;
      }
      else
      {
        v13 = v11 - 48;
      }
      v9 = v13 + 16 * v9;
      goto LABEL_52;
    }
    if ( a2 )
    {
      if ( (v8 & 1) != 0 )
      {
        v15 = (unsigned int)(v10 + 1);
        v14 = a2->i32[(unsigned int)v10] | v9;
      }
      else
      {
        v14 = v9 << 16;
        v15 = v10;
      }
      a2->i32[(unsigned int)v10] = v14;
      v10 = v15;
    }
    if ( ++v8 == 6 )
      v17 = v7;
    else
      v17 = 0;
    if ( v17 != 1 )
    {
      if ( v8 > 7 )
        return 0;
LABEL_35:
      if ( v3[1] == 58 )
      {
        if ( v3[2] == 58 )
          return 0;
        while ( v4 )
        {
          if ( (v8 & 1) != 0 )
          {
            v10 = (unsigned int)(v10 + 1);
          }
          else if ( a2 )
          {
            a2->i32[(unsigned int)v10] = 0;
          }
          ++v8;
          --v4;
          if ( v8 == 8 )
            return 0;
        }
        v9 = 0;
        ++v3;
      }
      else
      {
        v9 = 0;
      }
LABEL_52:
      ++v3;
      continue;
    }
    break;
  }
  v18 = ip4addr_aton(v3 + 1, &v27);
  if ( a2 && v18 )
  {
    a2->i32[3] = bswap32(v27);
    v8 = 7;
LABEL_60:
    *a2 = vrev32q_s8(*a2);
    a2[1].i8[0] = 0;
    if ( *v3 == 37 )
    {
      v23 = (unsigned __int8)v3[1];
      v22 = v3 + 1;
      if ( v23 )
      {
        v24 = netif_find(v22);
        if ( v24 )
        {
          if ( (a2->i32[0] & 0xC0FF) == 0x80FE || (v25 = a2->i32[0] & 0x8FFF, v25 == 767) || v25 == 511 )
            v26 = *(_BYTE *)(v24 + 214) + 1;
          else
            v26 = 0;
          a2[1].i8[0] = v26;
        }
      }
    }
    return v8 == 7;
  }
  if ( !v18 )
  {
    v8 = 6;
    goto LABEL_35;
  }
  return 1;
}
