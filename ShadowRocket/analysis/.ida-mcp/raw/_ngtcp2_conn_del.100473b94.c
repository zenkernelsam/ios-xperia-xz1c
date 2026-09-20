// _ngtcp2_conn_del @ 0x100473b94
__int64 __fastcall ngtcp2_conn_del(__int64 result)
{
  _QWORD *v1; // x19
  __int64 v2; // x8
  __int64 v3; // x8
  __int64 v4; // x8
  __int64 v5; // x8
  __int64 v6; // x8
  __int64 v7; // x8
  __int64 v8; // x8
  __int64 v9; // x9
  __int64 v10; // x8
  __int64 v11; // x9
  __int64 v12; // x8
  __int64 v13; // x9
  __int64 v14; // x8
  __int64 v15; // x9
  __int64 v16; // x20
  __int64 v17; // x21
  __int64 v18; // x1
  __int64 v19; // x22

  if ( result )
  {
    v1 = (_QWORD *)result;
    ngtcp2_qlog_end(result + 8576);
    v2 = v1[822];
    if ( v2 )
      sub_100473ED4(v1, v2 + 16);
    sub_100473EFC(v1, v1 + 823);
    v3 = v1[956];
    if ( v3 )
      sub_100473ED4(v1, v3 + 16);
    v4 = v1[955];
    if ( v4 )
      sub_100473ED4(v1, v4 + 16);
    v5 = v1[954];
    if ( v5 )
      sub_100473ED4(v1, v5 + 16);
    v6 = v1[122];
    if ( v6 )
      sub_100473ED4(v1, v6 + 16);
    sub_100473EFC(v1, v1 + 123);
    v7 = v1[119];
    if ( v7 )
      sub_100473ED4(v1, v7 + 16);
    sub_100473EFC(v1, v1 + 120);
    v8 = v1[89];
    if ( v8 )
    {
      v9 = *(_QWORD *)(v8 + 256);
      if ( v9 )
      {
        sub_100473ED4(v1, v9 + 16);
        v8 = v1[89];
      }
      sub_100473EFC(v1, v8 + 264);
      v10 = v1[89];
      v11 = *(_QWORD *)(v10 + 232);
      if ( v11 )
      {
        sub_100473ED4(v1, v11 + 16);
        v10 = v1[89];
      }
      sub_100473EFC(v1, v10 + 240);
    }
    v12 = v1[88];
    if ( v12 )
    {
      v13 = *(_QWORD *)(v12 + 256);
      if ( v13 )
      {
        sub_100473ED4(v1, v13 + 16);
        v12 = v1[88];
      }
      sub_100473EFC(v1, v12 + 264);
      v14 = v1[88];
      v15 = *(_QWORD *)(v14 + 232);
      if ( v15 )
      {
        sub_100473ED4(v1, v15 + 16);
        v14 = v1[88];
      }
      sub_100473EFC(v1, v14 + 240);
    }
    sub_100473ED4(v1, v1 + 965);
    ngtcp2_transport_params_del(v1[914], v1[1240]);
    ngtcp2_transport_params_del(v1[915], v1[1240]);
    sub_100473F24(v1);
    ngtcp2_mem_free(v1[1240], v1[961]);
    ngtcp2_mem_free(v1[1240], v1[959]);
    ngtcp2_mem_free(v1[1240], v1[845]);
    ngtcp2_crypto_km_del((_QWORD *)v1[956], v1[1240]);
    ngtcp2_crypto_km_del((_QWORD *)v1[955], v1[1240]);
    ngtcp2_crypto_km_del((_QWORD *)v1[954], v1[1240]);
    ngtcp2_crypto_km_del((_QWORD *)v1[822], v1[1240]);
    sub_100473F9C(v1 + 90, v1[1240]);
    sub_100474040(v1[89], v1[1240]);
    sub_100474040(v1[88], v1[1240]);
    ngtcp2_pmtud_del(v1[1058]);
    ngtcp2_pv_del(v1[1057]);
    ngtcp2_mem_free(v1[1240], v1[819]);
    ngtcp2_idtr_free(v1 + 935);
    ngtcp2_idtr_free(v1 + 916);
    ngtcp2_pq_free(v1 + 739);
    ngtcp2_map_each(v1 + 1020, sub_100474074, v1);
    ngtcp2_map_free(v1 + 1020);
    ngtcp2_pq_free(v1 + 731);
    v16 = v1[1240];
    v17 = ngtcp2_ksl_begin(v1 + 715);
    v19 = v18;
    while ( v19 != *(_DWORD *)(v17 + 280) || *(_QWORD *)v17 )
    {
      ngtcp2_mem_free(v16, *(_QWORD *)(v17 + 8 * v19++ + 16));
      if ( v19 == *(_DWORD *)(v17 + 280) )
      {
        if ( *(_QWORD *)v17 )
        {
          v19 = 0;
          v17 = *(_QWORD *)v17;
        }
      }
    }
    ngtcp2_ksl_free(v1 + 715);
    ngtcp2_gaptr_free(v1 + 697);
    ngtcp2_objalloc_free(v1 + 16);
    ngtcp2_objalloc_free(v1 + 8);
    ngtcp2_objalloc_free(v1);
    return ngtcp2_mem_free(v1[1240], v1);
  }
  return result;
}
