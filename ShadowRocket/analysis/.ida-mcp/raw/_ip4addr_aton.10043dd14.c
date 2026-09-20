// _ip4addr_aton @ 0x10043dd14
__int64 __fastcall ip4addr_aton(char *a1, _DWORD *a2)
{
  int v2; // w8
  char *v3; // x20
  unsigned __int64 v4; // x22
  unsigned __int8 v5; // t1
  int v6; // w19
  int v7; // w28
  int v8; // w25
  unsigned int v9; // w23
  __darwin_ct_rune_t v10; // w21
  __uint32_t v11; // w8
  int v12; // w0
  int v13; // w10
  char v14; // t1
  __int64 result; // x0
  unsigned __int64 v16; // x8
  _DWORD *v17; // x11
  int v18; // w8
  unsigned int v20; // [xsp+8h] [xbp-68h]
  unsigned int v21; // [xsp+Ch] [xbp-64h]
  unsigned int v22; // [xsp+10h] [xbp-60h]

  v2 = (unsigned __int8)*a1;
  if ( (unsigned int)(v2 - 48) > 9 )
    return 0;
  v3 = a1;
  v4 = 0;
  while ( 2 )
  {
    if ( (unsigned __int8)v2 == 48 )
    {
      v2 = (unsigned __int8)v3[1];
      if ( (v2 & 0xFFFFFFDF) != 0x58 )
      {
        v7 = 0;
        v8 = 0;
        v6 = 8;
        ++v3;
        goto LABEL_9;
      }
      v5 = v3[2];
      v3 += 2;
      LOBYTE(v2) = v5;
      v6 = 16;
      v7 = 1;
    }
    else
    {
      v7 = 0;
      v6 = 10;
    }
    v8 = 1;
LABEL_9:
    v9 = 0;
    ++v3;
    while ( 1 )
    {
      v10 = (unsigned __int8)v2;
      if ( (unsigned int)(unsigned __int8)v2 - 48 > 9 )
        break;
      if ( (((v2 & 0xF8) != 48) & ~v8) != 0 )
        goto LABEL_23;
      v9 = v9 * v6 + (char)v2 - 48;
LABEL_22:
      v14 = *v3++;
      LOBYTE(v2) = v14;
    }
    if ( v7 )
    {
      v11 = _DefaultRuneLocale.__runetype[(unsigned __int8)v2];
      if ( (v11 & 0x10000) != 0 )
      {
        if ( (v10 & 0x80) != 0 )
          v12 = __maskrune(v10, 0x1000u);
        else
          v12 = v11 & 0x1000;
        if ( v12 )
          v13 = -97;
        else
          v13 = -65;
        v9 = ((char)v10 + 10 + v13) | (16 * v9);
        goto LABEL_22;
      }
    }
LABEL_23:
    if ( v10 == 46 )
    {
      if ( v4 > 0xB )
        return 0;
      *(unsigned int *)((char *)&v20 + v4) = v9;
      v4 += 4LL;
      v2 = (unsigned __int8)*v3;
      if ( (unsigned int)(v2 - 48) >= 0xA )
        return 0;
      continue;
    }
    break;
  }
  if ( v10 )
  {
    if ( (v10 & 0x80) != 0 )
    {
      result = __maskrune(v10, 0x4000u);
      if ( !(_DWORD)result )
        return result;
    }
    else
    {
      result = _DefaultRuneLocale.__runetype[v10] & 0x4000;
      if ( !(_DWORD)result )
        return result;
    }
  }
  v16 = v4 >> 2;
  if ( v4 >> 2 == 3 )
  {
    v17 = a2;
    if ( v9 > 0xFF )
      return 0;
    result = 0;
    if ( v20 <= 0xFF && v21 <= 0xFF && v22 <= 0xFF )
    {
      v18 = (v20 << 24) | (v21 << 16) | (v22 << 8);
      goto LABEL_48;
    }
  }
  else
  {
    v17 = a2;
    if ( v16 != 2 )
    {
      if ( v16 != 1 )
        goto LABEL_49;
      if ( !HIBYTE(v9) && v20 <= 0xFF )
      {
        v9 |= v20 << 24;
        goto LABEL_49;
      }
      return 0;
    }
    if ( HIWORD(v9) )
      return 0;
    result = 0;
    if ( v20 <= 0xFF && v21 <= 0xFF )
    {
      v18 = (v20 << 24) | (v21 << 16);
LABEL_48:
      v9 |= v18;
LABEL_49:
      if ( v17 )
        *v17 = bswap32(v9);
      return 1;
    }
  }
  return result;
}
