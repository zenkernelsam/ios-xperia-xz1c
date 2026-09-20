// _quic_extract_sni_from_tls @ 0x1004b4f60
__int64 __fastcall quic_extract_sni_from_tls(_BYTE *a1, unsigned __int64 a2, void *__dst, size_t a4)
{
  __int64 v4; // x9
  unsigned __int64 v5; // x8
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x10
  __int64 v8; // x8
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x11
  unsigned __int64 v13; // x8
  unsigned __int64 v14; // x10
  unsigned __int16 *v15; // x9
  __int64 v16; // x12
  unsigned int v17; // w13
  unsigned __int64 v19; // x10
  size_t v20; // x20

  if ( a2 < 0x2B )
    return 0xFFFFFFFFLL;
  if ( *a1 != 1 )
    return 0xFFFFFFFFLL;
  v4 = (unsigned __int8)a1[38];
  if ( v4 + 41 > a2 )
    return 0xFFFFFFFFLL;
  v5 = v4 + 41 + __rev16(*(unsigned __int16 *)&a1[v4 + 39]);
  if ( v5 >= a2 )
    return 0xFFFFFFFFLL;
  v6 = v5 + (unsigned __int8)a1[v5];
  v7 = v6 + 3;
  if ( v6 + 3 > a2 )
    return 0xFFFFFFFFLL;
  v11 = __rev16(*(unsigned __int16 *)&a1[v6 + 1]) + v7;
  if ( v11 >= a2 )
    v12 = a2;
  else
    v12 = v11;
  do
  {
    v13 = v7;
    v14 = v7 + 4;
    if ( v14 > v12 )
      return 0xFFFFFFFFLL;
    v15 = (unsigned __int16 *)&a1[v13];
    v16 = __rev16(*(unsigned __int16 *)&a1[v13 + 2]);
    v7 = v14 + v16;
    if ( v7 > a2 )
      return 0xFFFFFFFFLL;
    v17 = __rev16(*v15);
  }
  while ( (unsigned int)v16 < 5 || v17 != 0 );
  if ( v13 + 6 >= a2 )
    return 0xFFFFFFFFLL;
  if ( a1[v13 + 6] )
    return 0xFFFFFFFFLL;
  v19 = v13 + 9;
  if ( v13 + 9 > a2 )
    return 0xFFFFFFFFLL;
  v20 = __rev16(*(unsigned __int16 *)((char *)v15 + 7));
  v8 = 0xFFFFFFFFLL;
  if ( v20 < a4 && v20 + v19 <= a2 )
  {
    memcpy(__dst, &a1[v19], v20);
    v8 = 0;
    *((_BYTE *)__dst + v20) = 0;
  }
  return v8;
}
