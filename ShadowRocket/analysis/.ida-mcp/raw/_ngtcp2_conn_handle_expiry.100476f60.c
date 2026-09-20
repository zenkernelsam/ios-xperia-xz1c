// _ngtcp2_conn_handle_expiry @ 0x100476f60
__int64 __fastcall ngtcp2_conn_handle_expiry(__int64 a1, unsigned __int64 a2)
{
  __int64 v4; // x0
  __int64 v5; // x8
  __int64 v6; // x21
  __int64 v7; // x22
  __int64 v8; // x23
  int v9; // w8
  unsigned __int64 v10; // x9
  __int64 v11; // x10
  unsigned __int64 v12; // x8
  bool v13; // cf
  unsigned __int64 v14; // x8
  __int64 v15; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 result; // x0
  __int64 v19; // x21
  unsigned __int64 v20; // x8
  unsigned __int64 v21; // x8
  __int64 v22; // x9
  __int64 v23; // x0
  unsigned __int64 v24; // x8
  __int64 v26; // x22
  unsigned int (__fastcall *v27)(__int64, __int64, _QWORD); // x8
  __int64 v28; // x0
  __int64 v29; // x8

  v4 = sub_100475A34(a1);
  if ( *(_DWORD *)(a1 + 2288) == 2 && (v5 = *(_QWORD *)(a1 + 7312)) != 0 )
    v6 = *(_QWORD *)(v5 + 272);
  else
    v6 = 0;
  if ( (unsigned __int64)(4LL * *(_QWORD *)(a1 + 8240)) <= 0xF4240 )
    v7 = 1000000;
  else
    v7 = 4LL * *(_QWORD *)(a1 + 8240);
  if ( (*(_BYTE *)(a1 + 9985) & 0x10) != 0 )
    sub_1005289B0(v4);
  v8 = *(_QWORD *)(a1 + 8232);
  if ( ngtcp2_conn_get_idle_expiry(a1) <= a2 )
    return 4294967058LL;
  ngtcp2_conn_cancel_expired_ack_delay_timer(a1, a2);
  v9 = *(_DWORD *)(a1 + 9984);
  if ( (v9 & 0x40) == 0 )
  {
    v10 = *(_QWORD *)(a1 + 8072);
    v11 = *(_QWORD *)(a1 + 8080);
    if ( v10 < ~v11 && v11 + v10 <= a2 )
      *(_DWORD *)(a1 + 9984) = v9 | 0x40;
  }
  v12 = *(_QWORD *)(a1 + 6016);
  if ( v12 != -1 )
  {
    v13 = a2 >= v12;
    v14 = a2 - v12;
    if ( v13 )
    {
      if ( v14 != 0 && v13 )
        *(_QWORD *)(a1 + 6024) += v14;
      *(_QWORD *)(a1 + 6016) = -1;
    }
  }
  ngtcp2_conn_remove_lost_pkt(a1, a2);
  v15 = *(_QWORD *)(a1 + 8456);
  if ( v15 )
    ngtcp2_pv_cancel_expired_timer(v15, a2);
  v16 = *(_QWORD *)(a1 + 8464);
  if ( v16 )
  {
    ngtcp2_pmtud_handle_expiry(v16, a2);
    if ( (unsigned int)ngtcp2_pmtud_finished(*(_QWORD *)(a1 + 8464)) )
    {
      v17 = *(_QWORD *)(a1 + 8464);
      if ( v17 )
      {
        ngtcp2_pmtud_del(v17);
        *(_QWORD *)(a1 + 8464) = 0;
      }
    }
  }
  if ( *(_QWORD *)(a1 + 8272) > a2 || (result = ngtcp2_conn_on_loss_detection_timer(a1, a2), !(_DWORD)result) )
  {
    v19 = v8 + v6 + v7;
    if ( !*(_QWORD *)(a1 + 2304)
      || (result = ngtcp2_dcidtr_retire_stale_bound_dcid(a1 + 2496, 3 * v19, a2, sub_100477754, a1), !(_DWORD)result) )
    {
      for ( ; !(unsigned int)ngtcp2_pq_empty(a1 + 5848); *(_QWORD *)(a1 + 5896) = v29 - 1 )
      {
        v23 = ngtcp2_pq_top(a1 + 5848);
        v24 = *(_QWORD *)(v23 + 48);
        if ( v24 >= ~v19 || v24 + v19 > a2 )
          break;
        v26 = v23;
        if ( (*(_BYTE *)(v23 + 56) & 2) == 0 )
          sub_100528A00();
        v27 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 344);
        if ( v27 && v27(a1, v23 + 16, *(_QWORD *)(a1 + 9968)) )
          return 4294966794LL;
        ngtcp2_ksl_remove(a1 + 5720, 0, v26 + 16);
        ngtcp2_pq_pop(a1 + 5848);
        v28 = ngtcp2_mem_free(*(_QWORD *)(a1 + 9920), v26);
        v29 = *(_QWORD *)(a1 + 5896);
        if ( !v29 )
          sub_1005289D8(v28);
      }
      result = ngtcp2_dcidtr_remove_stale_retired_dcid(a1 + 2496, v19, a2, sub_1004852C4, a1);
      if ( !(_DWORD)result )
      {
        if ( *(_DWORD *)(a1 + 9992) )
        {
          if ( *(_QWORD *)(a1 + 6576) )
          {
            v20 = *(_QWORD *)(a1 + 6640);
            if ( v20 < ~(3 * v19) && v20 + 3 * v19 <= a2 )
              sub_1004767CC(a1);
          }
        }
        if ( (*(_BYTE *)(a1 + 9984) & 1) != 0 && *(_QWORD *)(a1 + 976) && *(_QWORD *)(a1 + 952) )
          return 0;
        v21 = *(_QWORD *)(a1 + 6728);
        v22 = *(_QWORD *)(a1 + 6824);
        if ( v21 >= ~v22 || v22 + v21 > a2 )
          return 0;
        else
          return 4294967060LL;
      }
    }
  }
  return result;
}
