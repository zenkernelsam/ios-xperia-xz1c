// _stun_parse_binding_response @ 0x1003a3388
__int64 __fastcall stun_parse_binding_response(unsigned __int8 *a1, unsigned __int64 a2, __int64 a3)
{
  unsigned int v3; // w8
  unsigned __int64 v4; // x8
  unsigned __int64 v5; // x11
  __int64 v7; // x8
  __int64 v9; // x12
  unsigned __int64 v10; // x13
  unsigned __int8 *v11; // x8
  __int64 v12; // x14
  unsigned int v13; // w13
  int v15; // w15
  __int64 v16; // x13
  unsigned int v17; // w12
  _OWORD *v18; // x10
  __int64 v19; // x11
  unsigned int v20; // w9
  unsigned int v21; // w8

  if ( a2 < 0x14 )
    return 0;
  if ( bswap32(*((_DWORD *)a1 + 1)) != 554869826 )
    return 0;
  v3 = *a1;
  if ( v3 > 0x3F || (a1[1] | (v3 << 8)) != 0x101 )
    return 0;
  v4 = __rev16(*((unsigned __int16 *)a1 + 1));
  v5 = v4 + 20;
  if ( v4 + 20 > a2 || v4 < 4 )
    return 0;
  v9 = 20;
  v10 = 24;
  while ( 1 )
  {
    v11 = &a1[v9];
    v12 = __rev16(*(unsigned __int16 *)&a1[v9 + 2]);
    if ( v10 + v12 > v5 )
      return 0;
    v13 = __rev16(*(unsigned __int16 *)v11);
    if ( v13 == 32 || v13 == 1 )
      break;
LABEL_21:
    v7 = 0;
    v16 = v9 + (((_DWORD)v12 + 3) & 0x1FFFC);
    v9 = v16 + 4;
    v10 = v16 + 8;
    if ( v10 > v5 )
      return v7;
  }
  if ( (unsigned int)v12 < 4 )
    return 0;
  v15 = v11[5];
  if ( v15 != 2 )
  {
    if ( v15 != 1 )
      goto LABEL_21;
    if ( (unsigned int)v12 < 8 )
      return 0;
    v20 = bswap32(*((unsigned __int16 *)v11 + 3)) >> 16;
    *(_BYTE *)a3 = 1;
    if ( v13 == 32 )
    {
      *(_WORD *)(a3 + 2) = v20 ^ 0x2112;
      v21 = *((_DWORD *)v11 + 2) ^ bswap32(0x2112A442u);
    }
    else
    {
      *(_WORD *)(a3 + 2) = v20;
      v21 = *((_DWORD *)v11 + 2);
    }
    *(_DWORD *)(a3 + 4) = v21;
    return 1;
  }
  if ( (unsigned int)v12 < 0x14 )
    return 0;
  v17 = bswap32(*((unsigned __int16 *)v11 + 3)) >> 16;
  v18 = v11 + 8;
  *(_BYTE *)a3 = 2;
  if ( v13 != 32 )
  {
    *(_WORD *)(a3 + 2) = v17;
    *(_OWORD *)(a3 + 4) = *v18;
    return 1;
  }
  v19 = 0;
  *(_WORD *)(a3 + 2) = v17 ^ 0x2112;
  do
  {
    *(_BYTE *)(a3 + 4 + v19) = a1[v19 + 4] ^ *((_BYTE *)v18 + v19);
    ++v19;
    v7 = 1;
  }
  while ( v19 != 16 );
  return v7;
}
