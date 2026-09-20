// _ngtcp2_conn_remove_lost_pkt @ 0x1004772e4
__int64 __fastcall ngtcp2_conn_remove_lost_pkt(__int64 a1, __int64 a2)
{
  __int64 v4; // x8
  __int64 v5; // x9
  unsigned __int64 v6; // x11
  __int64 v7; // x8
  __int64 v8; // x9
  unsigned __int64 v9; // x11
  __int64 v10; // x8
  unsigned __int64 v11; // x10

  v4 = *(_QWORD *)(a1 + 704);
  if ( v4 )
  {
    if ( *(_DWORD *)(v4 + 1568) == 2 )
    {
      v5 = *(_QWORD *)(a1 + 7312);
      if ( v5 )
        v5 = *(_QWORD *)(v5 + 272);
    }
    else
    {
      v5 = 0;
    }
    v6 = 4LL * *(_QWORD *)(a1 + 8240);
    if ( v6 <= 0xF4240 )
      v6 = 1000000;
    ngtcp2_rtb_remove_expired_lost_pkt(v4 + 1312, 3 * (*(_QWORD *)(a1 + 8232) + v5 + v6), a2);
  }
  v7 = *(_QWORD *)(a1 + 712);
  if ( v7 )
  {
    if ( *(_DWORD *)(v7 + 1568) == 2 )
    {
      v8 = *(_QWORD *)(a1 + 7312);
      if ( v8 )
        v8 = *(_QWORD *)(v8 + 272);
    }
    else
    {
      v8 = 0;
    }
    v9 = 4LL * *(_QWORD *)(a1 + 8240);
    if ( v9 <= 0xF4240 )
      v9 = 1000000;
    ngtcp2_rtb_remove_expired_lost_pkt(v7 + 1312, 3 * (*(_QWORD *)(a1 + 8232) + v8 + v9), a2);
  }
  if ( *(_DWORD *)(a1 + 2288) == 2 )
  {
    v10 = *(_QWORD *)(a1 + 7312);
    if ( v10 )
      v10 = *(_QWORD *)(v10 + 272);
  }
  else
  {
    v10 = 0;
  }
  v11 = 4LL * *(_QWORD *)(a1 + 8240);
  if ( v11 <= 0xF4240 )
    v11 = 1000000;
  return ngtcp2_rtb_remove_expired_lost_pkt(a1 + 2032, 3 * (*(_QWORD *)(a1 + 8232) + v10 + v11), a2);
}
