// _ip6addr_ntoa_r @ 0x10043f21c
__int64 __fastcall ip6addr_ntoa_r(_DWORD *a1, __int64 a2, int a3)
{
  __int64 v3; // x19
  int v4; // w8
  unsigned int v5; // w9
  int v6; // w13
  int v7; // w12
  unsigned int v8; // w14
  unsigned int v9; // w15
  char v10; // w15
  unsigned int v11; // w15
  char v12; // w15
  unsigned int v13; // w15
  char v14; // w15
  unsigned int v15; // w15
  char v16; // w16
  char v17; // w14
  int v19; // [xsp+Ch] [xbp-14h] BYREF

  v3 = a2;
  if ( !*a1 && !a1[1] && a1[2] == -65536 )
  {
    if ( a3 < 8 )
      return 0;
    *(_QWORD *)a2 = 0x3A464646463A3ALL;
    v19 = a1[3];
    if ( ip4addr_ntoa_r(&v19, (_BYTE *)(a2 + 7), a3 - 7) != (_BYTE *)(a2 + 7) )
      return 0;
    return v3;
  }
  v4 = 0;
  v5 = 0;
  v6 = 0;
  v7 = 0;
  while ( 1 )
  {
    v8 = bswap32(a1[v5 >> 1]) >> (v4 & 0x10 ^ 0x10);
    if ( (_WORD)v8 )
    {
      if ( v6 == 1 )
        v6 = 2;
LABEL_12:
      if ( v4 )
      {
        *(_BYTE *)(a2 + v7++) = 58;
        if ( v7 >= a3 )
          return 0;
      }
      v9 = v8 & 0xF000;
      if ( (v8 & 0xF000) != 0 )
      {
        v10 = v9 >= 0xA000 ? (v9 >> 12) + 55 : (v9 >> 12) | 0x30;
        *(_BYTE *)(a2 + v7++) = v10;
        if ( v7 >= a3 )
          return 0;
      }
      if ( (v8 & 0xFF00) != 0 )
      {
        v11 = (v8 >> 8) & 0xF;
        if ( v11 >= 0xA )
          v12 = v11 + 55;
        else
          v12 = v11 | 0x30;
        *(_BYTE *)(a2 + v7) = v12;
        if ( v7 + 1 >= a3 )
          return 0;
        v13 = v8 & 0xF0;
        ++v7;
      }
      else
      {
        v13 = v8 & 0xF0;
        if ( (v8 & 0xF0) == 0 )
          goto LABEL_35;
      }
      if ( v13 >= 0xA0 )
        v14 = (v13 >> 4) + 55;
      else
        v14 = (v13 >> 4) | 0x30;
      *(_BYTE *)(a2 + v7++) = v14;
      if ( v7 >= a3 )
        return 0;
LABEL_35:
      v15 = v8 & 0xF;
      v16 = v8 & 0xF | 0x30;
      v17 = (v8 & 0xF) + 55;
      if ( v15 < 0xA )
        v17 = v16;
      *(_BYTE *)(a2 + v7++) = v17;
      if ( v7 >= a3 )
        return 0;
      goto LABEL_38;
    }
    if ( v5 == 7 && v6 == 1 )
      break;
    if ( v6 )
    {
      if ( v6 != 1 )
        goto LABEL_12;
    }
    else
    {
      if ( (unsigned __int16)(bswap32(a1[(v5 + 1) >> 1]) >> (v4 & 0x10)) )
      {
        v6 = 0;
        goto LABEL_12;
      }
      *(_BYTE *)(a2 + v7) = 58;
      if ( v7 + 1 >= a3 )
        return 0;
      v6 = 1;
      ++v7;
    }
LABEL_38:
    ++v5;
    v4 += 16;
    if ( v4 == 128 )
      goto LABEL_45;
  }
  *(_BYTE *)(a2 + v7++) = 58;
  if ( v7 >= a3 )
    return 0;
LABEL_45:
  *(_BYTE *)(a2 + v7) = 0;
  return v3;
}
