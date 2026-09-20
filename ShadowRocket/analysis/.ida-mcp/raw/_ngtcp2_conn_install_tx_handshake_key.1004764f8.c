// _ngtcp2_conn_install_tx_handshake_key @ 0x1004764f8
__int64 __fastcall ngtcp2_conn_install_tx_handshake_key(__int64 a1, void **a2, const void *a3, size_t a4, _QWORD *a5)
{
  __int64 v6; // x23
  _QWORD **v7; // x20
  __int64 v9; // x22
  unsigned int (__fastcall *v10)(__int64, __int64, _QWORD); // x8

  if ( a4 <= 7 )
    sub_1005287A8();
  v6 = *(_QWORD *)(a1 + 712);
  if ( !v6 )
    sub_100528780();
  if ( *(_QWORD *)(v6 + 240) )
    sub_100528730();
  v7 = (_QWORD **)(v6 + 232);
  if ( *(_QWORD *)(v6 + 232) )
    sub_100528758();
  v9 = ngtcp2_crypto_km_new((void ***)(v6 + 232), 0, 0, a2, a3, a4, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)v9 )
  {
    *(_QWORD *)(v6 + 240) = *a5;
    if ( !*(_DWORD *)(a1 + 9992) || (v9 = ngtcp2_conn_commit_local_transport_params(a1), !(_DWORD)v9) )
    {
      v10 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 504);
      if ( !v10 || !v10(a1, 1, *(_QWORD *)(a1 + 9968)) )
        return 0;
      v9 = 4294966794LL;
    }
    ngtcp2_crypto_km_del(*v7, *(_QWORD *)(a1 + 9920));
    *v7 = 0;
    *(_QWORD *)(v6 + 240) = 0;
  }
  return v9;
}
