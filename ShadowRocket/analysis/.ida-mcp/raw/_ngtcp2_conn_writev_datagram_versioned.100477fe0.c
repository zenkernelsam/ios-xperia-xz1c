// _ngtcp2_conn_writev_datagram_versioned @ 0x100477fe0
__int64 __fastcall ngtcp2_conn_writev_datagram_versioned(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        _DWORD *a7,
        int a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12)
{
  __int64 v20; // x8
  unsigned __int64 v21; // x19
  __int64 v23; // [xsp+8h] [xbp-88h]
  int v24; // [xsp+10h] [xbp-80h] BYREF
  __int64 v25; // [xsp+18h] [xbp-78h]
  __int64 v26; // [xsp+20h] [xbp-70h]
  __int64 v27; // [xsp+28h] [xbp-68h]
  _DWORD *v28; // [xsp+30h] [xbp-60h]
  int v29; // [xsp+38h] [xbp-58h]

  if ( a7 )
    *a7 = 0;
  v20 = *(_QWORD *)(a1 + 7312);
  if ( !v20 || !*(_QWORD *)(v20 + 280) )
    return -204;
  if ( ngtcp2_vec_len_varint(a10) == -1 )
    return -201;
  v23 = a6;
  v21 = *(_QWORD *)(*(_QWORD *)(a1 + 7312) + 280LL);
  if ( v21 < ngtcp2_pkt_datagram_framelen() )
    return -201;
  v24 = 1;
  v25 = a10;
  v26 = a11;
  v27 = a9;
  v28 = a7;
  v29 = a8;
  return sub_100477EF8(a1, a2, a3, a4, a5, v23, (4 * a8) & 8, &v24, a12);
}
