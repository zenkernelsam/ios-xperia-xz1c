// _ngtcp2_conn_install_0rtt_key @ 0x1004765e0
__int64 __fastcall ngtcp2_conn_install_0rtt_key(__int64 a1, void **a2, const void *a3, size_t a4, _QWORD *a5)
{
  _QWORD *v6; // x20
  __int64 result; // x0
  __int64 (__fastcall *v9)(__int64, __int64, _QWORD); // x8

  if ( a4 <= 7 )
    sub_100528820();
  if ( *(_QWORD *)(a1 + 6584) )
    sub_1005287D0();
  v6 = (_QWORD *)(a1 + 6576);
  if ( *(_QWORD *)(a1 + 6576) )
    sub_1005287F8();
  result = ngtcp2_crypto_km_new((void ***)(a1 + 6576), 0, 0, a2, a3, a4, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)result )
  {
    *(_QWORD *)(a1 + 6584) = *a5;
    *(_DWORD *)(a1 + 9984) |= 0x8000u;
    if ( *(_DWORD *)(a1 + 9992) )
    {
      v9 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a1 + 496);
      if ( v9 )
        goto LABEL_8;
    }
    else
    {
      v9 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a1 + 504);
      if ( v9 )
      {
LABEL_8:
        result = v9(a1, 3, *(_QWORD *)(a1 + 9968));
        if ( (_DWORD)result )
        {
          ngtcp2_crypto_km_del(*(_QWORD **)(a1 + 6576), *(_QWORD *)(a1 + 9920));
          *v6 = 0;
          *(_QWORD *)(a1 + 6584) = 0;
          return 4294966794LL;
        }
        return result;
      }
    }
    return 0;
  }
  return result;
}
