// _ngtcp2_conn_update_pkt_tx_time @ 0x10047db98
__int64 __fastcall ngtcp2_conn_update_pkt_tx_time(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x8
  unsigned __int64 v6; // x9
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x10
  unsigned __int64 v9; // x9

  result = sub_100475A34(a1);
  v5 = *(_QWORD *)(a1 + 6008);
  if ( v5 )
  {
    v6 = *(_QWORD *)(a1 + 8376) * v5;
    v7 = v6 >> 10;
    if ( *(_DWORD *)(a1 + 9988) == 3 )
    {
      v8 = *(_QWORD *)(a1 + 6024);
      if ( v7 < v8 )
        v8 = v6 >> 10;
      v9 = v6 >> 11;
    }
    else
    {
      v9 = v6 >> 11;
      v8 = *(_QWORD *)(a1 + 6024);
    }
    if ( v9 >= v8 )
      v9 = v8;
    *(_QWORD *)(a1 + 6024) = v8 - v9;
    *(_QWORD *)(a1 + 6016) = v7 + a2 - v9;
    *(_QWORD *)(a1 + 6008) = 0;
  }
  return result;
}
