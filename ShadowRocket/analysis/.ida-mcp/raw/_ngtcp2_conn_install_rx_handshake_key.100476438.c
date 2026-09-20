// _ngtcp2_conn_install_rx_handshake_key @ 0x100476438
__int64 __fastcall ngtcp2_conn_install_rx_handshake_key(_QWORD *a1, void **a2, const void *a3, size_t a4, _QWORD *a5)
{
  __int64 v6; // x21
  __int64 result; // x0
  __int64 (__fastcall *v9)(_QWORD *, __int64, _QWORD); // x8

  if ( a4 <= 7 )
    sub_100528708();
  v6 = a1[89];
  if ( !v6 )
    sub_1005286E0();
  if ( *(_QWORD *)(v6 + 264) )
    sub_100528690();
  if ( *(_QWORD *)(v6 + 256) )
    sub_1005286B8();
  result = ngtcp2_crypto_km_new((void ***)(v6 + 256), 0, 0, a2, a3, a4, a1[1240]);
  if ( !(_DWORD)result )
  {
    *(_QWORD *)(v6 + 264) = *a5;
    v9 = (__int64 (__fastcall *)(_QWORD *, __int64, _QWORD))a1[62];
    if ( v9 )
    {
      result = v9(a1, 1, a1[1246]);
      if ( (_DWORD)result )
      {
        ngtcp2_crypto_km_del(*(_QWORD **)(v6 + 256), a1[1240]);
        *(_QWORD *)(v6 + 256) = 0;
        *(_QWORD *)(v6 + 264) = 0;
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
