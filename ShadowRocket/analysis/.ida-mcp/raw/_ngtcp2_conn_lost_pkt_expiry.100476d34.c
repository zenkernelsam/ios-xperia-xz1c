// _ngtcp2_conn_lost_pkt_expiry @ 0x100476d34
unsigned __int64 __fastcall ngtcp2_conn_lost_pkt_expiry(__int64 a1)
{
  __int64 v2; // x8
  __int64 v3; // x0
  __int64 v4; // x8
  unsigned __int64 v5; // x20
  unsigned __int64 v6; // x10
  __int64 v7; // x8
  __int64 v8; // x0
  __int64 v9; // x8
  unsigned __int64 v10; // x10
  unsigned __int64 v11; // x8
  __int64 v12; // x0
  __int64 v13; // x8
  unsigned __int64 v15; // x10
  unsigned __int64 v16; // x8

  v2 = *(_QWORD *)(a1 + 704);
  if ( !v2 || (v3 = ngtcp2_rtb_lost_pkt_ts(v2 + 1312), v3 == -1) )
  {
    v5 = -1;
  }
  else
  {
    if ( *(_DWORD *)(*(_QWORD *)(a1 + 704) + 1568LL) == 2 )
    {
      v4 = *(_QWORD *)(a1 + 7312);
      if ( v4 )
        v4 = *(_QWORD *)(v4 + 272);
    }
    else
    {
      v4 = 0;
    }
    v6 = 4LL * *(_QWORD *)(a1 + 8240);
    if ( v6 <= 0xF4240 )
      v6 = 1000000;
    v5 = 3 * (*(_QWORD *)(a1 + 8232) + v4 + v6) + v3;
  }
  v7 = *(_QWORD *)(a1 + 712);
  if ( v7 )
  {
    v8 = ngtcp2_rtb_lost_pkt_ts(v7 + 1312);
    if ( v8 != -1 )
    {
      if ( *(_DWORD *)(*(_QWORD *)(a1 + 712) + 1568LL) == 2 )
      {
        v9 = *(_QWORD *)(a1 + 7312);
        if ( v9 )
          v9 = *(_QWORD *)(v9 + 272);
      }
      else
      {
        v9 = 0;
      }
      v10 = 4LL * *(_QWORD *)(a1 + 8240);
      if ( v10 <= 0xF4240 )
        v10 = 1000000;
      v11 = 3 * (*(_QWORD *)(a1 + 8232) + v9 + v10) + v8;
      if ( v5 >= v11 )
        v5 = v11;
    }
  }
  v12 = ngtcp2_rtb_lost_pkt_ts(a1 + 2032);
  if ( v12 == -1 )
    return v5;
  if ( *(_DWORD *)(a1 + 2288) == 2 )
  {
    v13 = *(_QWORD *)(a1 + 7312);
    if ( v13 )
      v13 = *(_QWORD *)(v13 + 272);
  }
  else
  {
    v13 = 0;
  }
  v15 = 4LL * *(_QWORD *)(a1 + 8240);
  if ( v15 <= 0xF4240 )
    v15 = 1000000;
  v16 = 3 * (*(_QWORD *)(a1 + 8232) + v13 + v15) + v12;
  if ( v5 >= v16 )
    return v16;
  else
    return v5;
}
