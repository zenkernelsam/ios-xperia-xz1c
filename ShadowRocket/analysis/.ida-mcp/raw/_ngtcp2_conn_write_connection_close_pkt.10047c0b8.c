// _ngtcp2_conn_write_connection_close_pkt @ 0x10047c0b8
__int64 __fastcall ngtcp2_conn_write_connection_close_pkt(
        __int64 a1,
        __int64 a2,
        _BYTE *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  _QWORD *v16; // x26
  _QWORD *v17; // x27
  __int64 result; // x0
  int v19; // w9
  unsigned __int64 v20; // x25
  unsigned __int64 v21; // x0
  __int64 v22; // x4

  v16 = *(_QWORD **)(a1 + 704);
  v17 = *(_QWORD **)(a1 + 712);
  if ( v16 && *v16 == 0x3FFFFFFFFFFFFFFFLL
    || v17 && *v17 == 0x3FFFFFFFFFFFFFFFLL
    || *(_QWORD *)(a1 + 720) == 0x3FFFFFFFFFFFFFFFLL )
  {
    return -214;
  }
  v19 = *(_DWORD *)(a1 + 192);
  if ( (unsigned int)(v19 - 5) < 2 )
    return 0;
  if ( !v19 )
    return -204;
  if ( a2 )
    ngtcp2_path_copy(a2);
  v20 = sub_100478E9C(a1, a1 + 2296, a5);
  if ( a3 )
    *a3 = 0;
  if ( *(_DWORD *)(a1 + 9992) )
  {
    v21 = sub_100478FE8(a1, a1 + 2296);
    if ( v20 >= v21 )
      v20 = v21;
  }
  if ( *(_DWORD *)(a1 + 192) == 4 || *(_DWORD *)(a1 + 9992) && *(_QWORD *)(a1 + 952) )
  {
    v22 = 64;
  }
  else if ( v17 && v17[29] )
  {
    v22 = 18;
  }
  else
  {
    if ( !v16 || !v16[29] )
      return -204;
    v22 = 16;
  }
  result = sub_10047C248(a1, a3, a4, v20, v22, a6, a7, a8, a9);
  if ( (result & 0x8000000000000000LL) == 0 )
    *(_DWORD *)(a1 + 192) = 5;
  return result;
}
