// _ngtcp2_pkt_crypto_max_datalen @ 0x1004905f4
__int64 __fastcall ngtcp2_pkt_crypto_max_datalen(__int64 a1, unsigned __int64 a2, unsigned __int64 a3)
{
  __int64 v5; // x0
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x9
  bool v10; // cf

  v5 = ngtcp2_put_uvarintlen(a1);
  if ( v5 + 2 >= a3 )
    return -1;
  v6 = ~v5 + a3;
  if ( a2 >> 30 && v6 >= 0x40000008 )
  {
    v7 = v6 - 8;
    if ( a2 < v7 )
      v7 = a2;
    v8 = 0x3FFFFFFFFFFFFFFFLL;
  }
  else if ( a2 < 0x4000 || v6 < 0x4004 )
  {
    if ( a2 < 0x40 || v6 < 0x42 )
    {
      v7 = v6 - 1;
      if ( a2 < v7 )
        v7 = a2;
      v10 = v7 >= 0x3F;
      v8 = 63;
      goto LABEL_19;
    }
    v7 = v6 - 2;
    if ( a2 < v7 )
      v7 = a2;
    v8 = 0x3FFF;
  }
  else
  {
    v7 = v6 - 4;
    if ( a2 < v7 )
      v7 = a2;
    v8 = 0x3FFFFFFF;
  }
  v10 = v7 >= v8;
LABEL_19:
  if ( v10 )
    return v8;
  else
    return v7;
}
