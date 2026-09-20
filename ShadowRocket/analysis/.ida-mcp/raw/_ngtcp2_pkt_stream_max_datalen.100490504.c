// _ngtcp2_pkt_stream_max_datalen @ 0x100490504
__int64 __fastcall ngtcp2_pkt_stream_max_datalen(
        unsigned __int64 a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4)
{
  __int64 v7; // x1
  __int64 v8; // x22
  __int64 v9; // x0
  unsigned __int64 v10; // x8
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x9
  bool v14; // cf

  v8 = ngtcp2_put_uvarintlen(a1, a2) + 1;
  if ( a2 )
    v9 = ngtcp2_put_uvarintlen(a2, v7);
  else
    v9 = 0;
  v10 = a4 - (v8 + v9);
  if ( a4 <= v8 + v9 )
    return -1;
  if ( a3 >> 30 && v10 >= 0x40000008 )
  {
    v11 = v10 - 8;
    if ( a3 < v11 )
      v11 = a3;
    v12 = 0x3FFFFFFFFFFFFFFFLL;
  }
  else if ( a3 < 0x4000 || v10 < 0x4004 )
  {
    if ( a3 < 0x40 || v10 < 0x42 )
    {
      v11 = v10 - 1;
      if ( a3 < v11 )
        v11 = a3;
      v14 = v11 >= 0x3F;
      v12 = 63;
      goto LABEL_22;
    }
    v11 = v10 - 2;
    if ( a3 < v11 )
      v11 = a3;
    v12 = 0x3FFF;
  }
  else
  {
    v11 = v10 - 4;
    if ( a3 < v11 )
      v11 = a3;
    v12 = 0x3FFFFFFF;
  }
  v14 = v11 >= v12;
LABEL_22:
  if ( v14 )
    return v12;
  else
    return v11;
}
