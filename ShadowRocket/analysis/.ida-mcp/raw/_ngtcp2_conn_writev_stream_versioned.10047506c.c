// _ngtcp2_conn_writev_stream_versioned @ 0x10047506c
__int64 __fastcall ngtcp2_conn_writev_stream_versioned(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        _QWORD *a7,
        int a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12)
{
  __int64 v20; // x0
  __int64 v21; // x27
  unsigned __int64 v22; // x0
  int *v24; // x7
  int v25; // [xsp+10h] [xbp-80h] BYREF
  __int64 v26; // [xsp+18h] [xbp-78h]
  __int64 v27; // [xsp+20h] [xbp-70h]
  __int64 v28; // [xsp+28h] [xbp-68h]
  _QWORD *v29; // [xsp+30h] [xbp-60h]
  int v30; // [xsp+38h] [xbp-58h]

  if ( a7 )
    *a7 = -1;
  if ( a9 == -1 )
    goto LABEL_13;
  v20 = ngtcp2_map_find(a1 + 8160);
  if ( !v20 )
    return -220;
  v21 = v20;
  if ( (*(_BYTE *)(v20 + 200) & 2) == 0 )
  {
    v22 = ngtcp2_vec_len_varint(a10);
    if ( v22 == -1 )
      return -201;
    if ( v22 || (a8 & 2) != 0 || (*(_BYTE *)(v21 + 201) & 0x10) == 0 )
    {
      if ( v22 > 0x3FFFFFFFFFFFFFFFLL - *(_QWORD *)(v21 + 48) || v22 > 0x3FFFFFFFFFFFFFFFLL - *(_QWORD *)(a1 + 5952) )
        return -201;
      v25 = 0;
      v26 = v21;
      v27 = a10;
      v28 = a11;
      v29 = a7;
      v24 = &v25;
      v30 = a8;
      return sub_100477EF8(a1, a2, a3, a4, a5, a6, (2 * (_BYTE)a8) & 8, v24, a12);
    }
LABEL_13:
    v24 = 0;
    return sub_100477EF8(a1, a2, a3, a4, a5, a6, (2 * (_BYTE)a8) & 8, v24, a12);
  }
  return -219;
}
