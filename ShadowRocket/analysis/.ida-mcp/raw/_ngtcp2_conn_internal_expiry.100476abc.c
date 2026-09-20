// _ngtcp2_conn_internal_expiry @ 0x100476abc
unsigned __int64 __fastcall ngtcp2_conn_internal_expiry(__int64 a1)
{
  __int64 v2; // x8
  __int64 v3; // x22
  __int64 v4; // x23
  __int64 v5; // x21
  unsigned __int64 expiry; // x20
  __int64 v7; // x9
  unsigned __int64 v8; // x9
  __int64 v9; // x21
  __int64 v10; // x8
  unsigned __int64 v11; // x9
  __int64 v12; // x0
  unsigned __int64 v13; // x8
  __int64 v14; // x0
  unsigned __int64 v15; // x8
  __int64 v16; // x8
  unsigned __int64 v17; // x8

  if ( *(_DWORD *)(a1 + 2288) == 2 && (v2 = *(_QWORD *)(a1 + 7312)) != 0 )
    v3 = *(_QWORD *)(v2 + 272);
  else
    v3 = 0;
  v4 = *(_QWORD *)(a1 + 8232);
  if ( (unsigned __int64)(4LL * *(_QWORD *)(a1 + 8240)) <= 0xF4240 )
    v5 = 1000000;
  else
    v5 = 4LL * *(_QWORD *)(a1 + 8240);
  if ( *(_QWORD *)(a1 + 8456) )
    expiry = ngtcp2_pv_next_expiry();
  else
    expiry = -1;
  v7 = *(_QWORD *)(a1 + 8464);
  if ( v7 )
  {
    v8 = *(_QWORD *)(v7 + 24);
    if ( expiry >= v8 )
      expiry = v8;
  }
  v9 = v4 + v3 + v5;
  if ( !(unsigned int)ngtcp2_pq_empty(a1 + 5848) )
  {
    v10 = *(_QWORD *)(ngtcp2_pq_top(a1 + 5848) + 48);
    v11 = v10 + v9;
    if ( expiry < v10 + v9 )
      v11 = expiry;
    if ( v10 != -1 )
      expiry = v11;
  }
  v12 = ngtcp2_dcidtr_earliest_retired_ts(a1 + 2496);
  v13 = v12 + v9;
  if ( expiry < v12 + v9 )
    v13 = expiry;
  if ( v12 != -1 )
    expiry = v13;
  if ( *(_QWORD *)(a1 + 2304) )
  {
    v14 = ngtcp2_dcidtr_earliest_bound_ts(a1 + 2496);
    v15 = v14 + 3 * v9;
    if ( expiry < v15 )
      v15 = expiry;
    if ( v14 != -1 )
      expiry = v15;
  }
  if ( !*(_DWORD *)(a1 + 9992) )
    return expiry;
  if ( !*(_QWORD *)(a1 + 6576) )
    return expiry;
  v16 = *(_QWORD *)(a1 + 6640);
  if ( v16 == -1 )
    return expiry;
  v17 = v16 + 3 * v9;
  if ( expiry >= v17 )
    return v17;
  else
    return expiry;
}
