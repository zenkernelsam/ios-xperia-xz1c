// _urlparse_parse_url @ 0x1004c86fc
__int64 __fastcall urlparse_parse_url(unsigned __int8 *a1, __int64 a2, int a3, __int64 a4)
{
  __int64 v4; // x29
  __int64 v5; // x30
  __int64 v6; // x8
  unsigned __int8 *v9; // x9
  __int64 v10; // x0
  unsigned int v11; // w10
  __int64 v12; // x8
  int v13; // w11
  unsigned __int8 *v16; // x8
  unsigned __int8 *v17; // x9
  int v18; // w10
  unsigned __int8 *v19; // x10
  unsigned int v20; // w13
  __int16 v21; // w11
  __int16 v22; // w12
  unsigned __int8 *v23; // x9
  int v24; // t1
  unsigned __int8 *v25; // [xsp+8h] [xbp-38h] BYREF
  unsigned __int8 *v26; // [xsp+10h] [xbp-30h]
  unsigned __int8 *v27; // [xsp+18h] [xbp-28h]
  __int64 v28; // [xsp+30h] [xbp-10h]
  __int64 v29; // [xsp+38h] [xbp-8h]

  if ( (unsigned __int64)(a2 - 0x10000) < 0xFFFFFFFFFFFF0001LL )
    return 0xFFFFFFFFLL;
  v28 = v4;
  v29 = v5;
  v25 = a1;
  v26 = a1;
  v9 = &a1[a2];
  v27 = &a1[a2];
  *(_OWORD *)a4 = 0u;
  *(_OWORD *)(a4 + 16) = 0u;
  if ( a3 )
    goto LABEL_4;
  v11 = *a1;
  v6 = 0xFFFFFFFFLL;
  if ( v11 > 0x60 )
  {
    if ( v11 - 97 > 0x19 )
      return v6;
    goto LABEL_12;
  }
  if ( v11 - 65 < 0x1A )
  {
LABEL_12:
    if ( a2 == 1 )
      return v6;
    ++a1;
    v12 = 1;
    while ( 1 )
    {
      v13 = *a1;
      if ( (unsigned int)(v13 - 65) > 0x39 || ((1LL << ((unsigned __int8)v13 - 65)) & 0x3FFFFFF03FFFFFFLL) == 0 )
        break;
      ++a1;
      if ( a2 == ++v12 )
        return 0xFFFFFFFFLL;
    }
    if ( v13 != 58 )
      return 0xFFFFFFFFLL;
    v26 = a1;
    *(_WORD *)a4 |= 1u;
    *(_WORD *)(a4 + 4) = 0;
    *(_WORD *)(a4 + 6) = v12;
    goto LABEL_23;
  }
  if ( v11 == 42 || v11 == 47 )
  {
LABEL_23:
    if ( (*(_WORD *)a4 & 1) == 0 )
    {
LABEL_24:
      v17 = v26;
      v16 = v27;
      if ( v26 != v27 )
      {
        v18 = *v26;
        if ( v18 != 63 )
        {
          if ( v18 != 47 && (v18 != 42 || (*(_WORD *)a4 & 2) != 0) )
            return 0xFFFFFFFFLL;
          v19 = ++v26;
          if ( v17 + 1 != v27 )
          {
            while ( 1 )
            {
              v20 = *v19;
              if ( v20 - 64 >= 0x3F )
              {
                if ( v20 > 0x3F )
                  return 0xFFFFFFFFLL;
                if ( ((1LL << v20) & 0x7FFFFFF600000000LL) == 0 )
                  break;
              }
              if ( ++v19 == v27 )
              {
                v19 = v27;
LABEL_35:
                v26 = v19;
                v21 = (__int16)v19;
                goto LABEL_37;
              }
            }
            if ( ((1LL << v20) & 0x8000000800000000LL) != 0 )
              goto LABEL_35;
            return 0xFFFFFFFFLL;
          }
          v21 = (__int16)v27;
LABEL_37:
          v22 = (__int16)v25;
          *(_WORD *)a4 |= 8u;
          *(_WORD *)(a4 + 16) = (_WORD)v17 - v22;
          *(_WORD *)(a4 + 18) = v21 - (_WORD)v17;
          v17 = v19;
        }
      }
      if ( v17 == v16 )
        goto LABEL_48;
      if ( *v17 == 63 )
      {
        v26 = v17 + 1;
        if ( (unsigned int)sub_1004C8B60(&v25, a4, 4) )
          return 0xFFFFFFFFLL;
        v17 = v26;
        v16 = v27;
      }
      if ( v17 == v16 )
        goto LABEL_48;
      v23 = v17 + 1;
      while ( v23 != v16 )
      {
        v24 = *v23++;
        if ( v24 != 35 )
        {
          v16 = v23 - 1;
          break;
        }
      }
      v26 = v16;
      if ( !(unsigned int)sub_1004C8B60(&v25, a4, 5) )
      {
LABEL_48:
        if ( !a3 || *(_WORD *)a4 == 6 )
          return 0;
      }
      return 0xFFFFFFFFLL;
    }
    if ( v9 - a1 < 3 || *a1 != 58 || a1[1] != 47 || a1[2] != 47 )
      return 0xFFFFFFFFLL;
    v26 = a1 + 3;
LABEL_4:
    v10 = sub_1004C89AC(&v25, a4);
    if ( (_DWORD)v10 )
      return v10;
    goto LABEL_24;
  }
  return v6;
}
