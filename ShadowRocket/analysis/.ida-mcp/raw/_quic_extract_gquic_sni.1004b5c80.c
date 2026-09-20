// _quic_extract_gquic_sni @ 0x1004b5c80
__int64 __fastcall quic_extract_gquic_sni(__int64 a1, unsigned __int64 a2, void *__dst, unsigned __int64 a4)
{
  __int64 v4; // x8
  unsigned __int64 v6; // x8
  unsigned int v7; // w10
  __int64 v8; // x10
  unsigned __int64 v10; // x8
  __int64 v11; // x10
  __int64 v12; // x9
  unsigned int v13; // w11
  _DWORD *v14; // x12
  __int64 v15; // x9
  unsigned int v16; // w14
  unsigned __int64 v17; // x20

  if ( a2 < 0xE )
    return 0xFFFFFFFFLL;
  v6 = 0;
  while ( 1 )
  {
    v7 = *(unsigned __int8 *)(a1 + v6 + 3);
    if ( v7 > 0x4B )
      break;
    if ( v7 == 67 )
    {
      v6 += 3LL;
      goto LABEL_16;
    }
    if ( v7 != 72 )
    {
LABEL_14:
      v6 += 4LL;
      goto LABEL_16;
    }
    v6 += 2LL;
LABEL_16:
    if ( v6 > a2 - 4 )
      return 0xFFFFFFFFLL;
  }
  if ( v7 == 76 )
    goto LABEL_13;
  if ( v7 != 79 )
    goto LABEL_14;
  v8 = a1 + v6;
  if ( *(_BYTE *)(a1 + v6) != 67 || *(_BYTE *)(v8 + 1) != 72 || *(_BYTE *)(v8 + 2) != 76 )
  {
LABEL_13:
    ++v6;
    goto LABEL_16;
  }
  if ( v6 + 6 > a2 )
    return 0xFFFFFFFFLL;
  v10 = v6 + 8;
  if ( v10 > a2 )
    return 0xFFFFFFFFLL;
  v11 = *(unsigned __int16 *)(v8 + 4);
  v12 = (unsigned int)(8 * v11);
  if ( v10 + v12 > a2 || !(_DWORD)v11 )
    return 0xFFFFFFFFLL;
  v13 = 0;
  v14 = (_DWORD *)(a1 + v10);
  v15 = a1 + v10 + v12;
  while ( 1 )
  {
    v16 = v14[1];
    if ( *v14 == 4804179 )
      break;
    v14 += 2;
    v4 = 0xFFFFFFFFLL;
    v13 = v16;
    if ( !--v11 )
      return v4;
  }
  v17 = v16 - v13;
  if ( v17 >= a4 || v15 - a1 + v13 + v17 > a2 )
    return 0xFFFFFFFFLL;
  memcpy(__dst, (const void *)(v15 + v13), v16 - v13);
  v4 = 0;
  *((_BYTE *)__dst + v17) = 0;
  return v4;
}
