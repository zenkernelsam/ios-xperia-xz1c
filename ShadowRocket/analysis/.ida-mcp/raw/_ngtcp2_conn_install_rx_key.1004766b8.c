// _ngtcp2_conn_install_rx_key @ 0x1004766b8
__int64 __fastcall ngtcp2_conn_install_rx_key(
        __int64 a1,
        const void *a2,
        size_t a3,
        void **a4,
        const void *a5,
        size_t a6,
        _QWORD *a7)
{
  _QWORD *v8; // x20
  __int64 result; // x0
  __int64 (__fastcall *v11)(__int64, __int64, _QWORD); // x8

  if ( a6 <= 7 )
    sub_100528898();
  if ( *(_QWORD *)(a1 + 984) )
    sub_100528848();
  v8 = (_QWORD *)(a1 + 976);
  if ( *(_QWORD *)(a1 + 976) )
    sub_100528870();
  result = ngtcp2_crypto_km_new((void ***)(a1 + 976), a2, a3, a4, a5, a6, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)result )
  {
    *(_QWORD *)(a1 + 984) = *a7;
    if ( !*(_DWORD *)(a1 + 9992) )
    {
      if ( *(_QWORD *)(a1 + 7320) )
      {
        ngtcp2_transport_params_del(*(_QWORD *)(a1 + 7312), *(_QWORD *)(a1 + 9920));
        *(_QWORD *)(a1 + 7312) = *(_QWORD *)(a1 + 7320);
        *(_QWORD *)(a1 + 7320) = 0;
        sub_1004767A8(a1);
        *(_QWORD *)(a1 + 5960) = *(_QWORD *)(*(_QWORD *)(a1 + 7312) + 216LL);
      }
      if ( *(_QWORD *)(a1 + 6576) )
        sub_1004767CC(a1);
    }
    v11 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a1 + 496);
    if ( v11 )
    {
      result = v11(a1, 2, *(_QWORD *)(a1 + 9968));
      if ( (_DWORD)result )
      {
        ngtcp2_crypto_km_del(*(_QWORD **)(a1 + 976), *(_QWORD *)(a1 + 9920));
        *v8 = 0;
        *(_QWORD *)(a1 + 984) = 0;
        return 4294966794LL;
      }
    }
    else
    {
      return 0;
    }
  }
  return result;
}
