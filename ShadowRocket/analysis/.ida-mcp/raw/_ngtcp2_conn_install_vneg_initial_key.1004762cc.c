// _ngtcp2_conn_install_vneg_initial_key @ 0x1004762cc
__int64 __fastcall ngtcp2_conn_install_vneg_initial_key(
        __int64 a1,
        int a2,
        _QWORD *a3,
        const void *a4,
        _QWORD *a5,
        _QWORD *a6,
        const void *a7,
        _QWORD *a8,
        size_t a9)
{
  __int64 v17; // x8
  __int64 v18; // x8
  __int64 v19; // x27
  _QWORD *v20; // x0

  if ( a9 <= 7 )
    sub_100528668();
  sub_100473EFC(a1, a1 + 8096);
  *(_QWORD *)(a1 + 8096) = 0;
  v17 = *(_QWORD *)(a1 + 8088);
  if ( v17 )
  {
    sub_100473ED4(a1, v17 + 16);
    ngtcp2_crypto_km_del(*(_QWORD **)(a1 + 8088), *(_QWORD *)(a1 + 9920));
    *(_QWORD *)(a1 + 8088) = 0;
  }
  sub_100473EFC(a1, a1 + 8112);
  *(_QWORD *)(a1 + 8112) = 0;
  v18 = *(_QWORD *)(a1 + 8104);
  if ( v18 )
  {
    sub_100473ED4(a1, v18 + 16);
    ngtcp2_crypto_km_del(*(_QWORD **)(a1 + 8104), *(_QWORD *)(a1 + 9920));
    *(_QWORD *)(a1 + 8104) = 0;
  }
  v19 = ngtcp2_crypto_km_new((void ***)(a1 + 8088), 0, 0, 0, a4, a9, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)v19 )
  {
    v19 = ngtcp2_crypto_km_new((void ***)(a1 + 8104), 0, 0, 0, a7, a9, *(_QWORD *)(a1 + 9920));
    v20 = *(_QWORD **)(a1 + 8088);
    if ( (_DWORD)v19 )
    {
      ngtcp2_crypto_km_del(v20, *(_QWORD *)(a1 + 9920));
      *(_QWORD *)(a1 + 8088) = 0;
    }
    else
    {
      v20[2] = *a3;
      *(_QWORD *)(a1 + 8096) = *a5;
      *(_QWORD *)(*(_QWORD *)(a1 + 8104) + 16LL) = *a6;
      *(_QWORD *)(a1 + 8112) = *a8;
      *(_DWORD *)(a1 + 8120) = a2;
    }
  }
  return v19;
}
