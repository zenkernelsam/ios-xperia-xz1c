// _ngtcp2_pkt_decode_datagram_frame @ 0x10048f234
__int64 __fastcall ngtcp2_pkt_decode_datagram_frame(_QWORD *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x19
  unsigned __int8 *v6; // x22
  __int64 v7; // x23
  unsigned __int64 v8; // x8
  unsigned __int8 **v9; // x9
  unsigned __int64 v10; // x24
  bool v11; // cf
  unsigned __int64 v12; // x19
  unsigned __int8 *uvarint; // x0
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x2
  unsigned __int64 v18; // [xsp+8h] [xbp-38h] BYREF

  if ( !a3 )
    sub_10052AEE0();
  v3 = a3;
  v6 = a2 + 1;
  v7 = *a2;
  if ( (_DWORD)v7 == 49 )
  {
    if ( a3 == 1 )
      return -217;
    v10 = ngtcp2_get_uvarintlen(a2 + 1) + 1;
    v11 = v3 >= v10;
    v12 = v3 - v10;
    if ( !v11 )
      return -217;
    uvarint = ngtcp2_get_uvarint(&v18, v6);
    v8 = v18;
    if ( v12 < v18 )
      return -217;
    v6 = uvarint;
    v3 = v18 + v10;
LABEL_5:
    *a1 = v7;
    if ( v8 )
    {
      v9 = (unsigned __int8 **)a1[3];
      *v9 = v6;
      v9[1] = (unsigned __int8 *)v8;
      v6 += v8;
      v8 = 1;
    }
    a1[2] = v8;
    if ( v6 - a2 != v3 )
      sub_10052AEB8();
    return v3;
  }
  if ( (_DWORD)v7 == 48 )
  {
    v8 = a3 - 1;
    goto LABEL_5;
  }
  v15 = ngtcp2_unreachable_fail("ngtcp2_pkt.c", 1489, "ngtcp2_pkt_decode_datagram_frame");
  return ngtcp2_pkt_decode_stream_frame(v15, v16, v17);
}
