// _ngtcp2_conn_install_initial_key @ 0x100476164
__int64 __fastcall ngtcp2_conn_install_initial_key(
        __int64 a1,
        _QWORD *a2,
        const void *a3,
        _QWORD *a4,
        void **a5,
        const void *a6,
        _QWORD *a7,
        size_t a8)
{
  __int64 v9; // x28
  __int64 v17; // x8
  __int64 v18; // x8
  void ***v19; // x24
  __int64 v20; // x27
  _QWORD *v21; // x0

  if ( a8 <= 7 )
    sub_100528640();
  v9 = *(_QWORD *)(a1 + 704);
  if ( !v9 )
    sub_100528618();
  sub_100473EFC(a1, v9 + 264);
  *(_QWORD *)(v9 + 264) = 0;
  v17 = *(_QWORD *)(v9 + 256);
  if ( v17 )
  {
    sub_100473ED4(a1, v17 + 16);
    ngtcp2_crypto_km_del(*(_QWORD **)(v9 + 256), *(_QWORD *)(a1 + 9920));
    *(_QWORD *)(v9 + 256) = 0;
  }
  sub_100473EFC(a1, v9 + 240);
  *(_QWORD *)(v9 + 240) = 0;
  v19 = (void ***)(v9 + 232);
  v18 = *(_QWORD *)(v9 + 232);
  if ( v18 )
  {
    sub_100473ED4(a1, v18 + 16);
    ngtcp2_crypto_km_del(*v19, *(_QWORD *)(a1 + 9920));
    *v19 = 0;
  }
  v20 = ngtcp2_crypto_km_new((void ***)(v9 + 256), 0, 0, 0, a3, a8, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)v20 )
  {
    v20 = ngtcp2_crypto_km_new(v19, 0, 0, 0, a6, a8, *(_QWORD *)(a1 + 9920));
    v21 = *(_QWORD **)(v9 + 256);
    if ( (_DWORD)v20 )
    {
      ngtcp2_crypto_km_del(v21, *(_QWORD *)(a1 + 9920));
      *(_QWORD *)(v9 + 256) = 0;
    }
    else
    {
      v21[2] = *a2;
      *(_QWORD *)(v9 + 264) = *a4;
      (*v19)[2] = *a5;
      *(_QWORD *)(v9 + 240) = *a7;
    }
  }
  return v20;
}
