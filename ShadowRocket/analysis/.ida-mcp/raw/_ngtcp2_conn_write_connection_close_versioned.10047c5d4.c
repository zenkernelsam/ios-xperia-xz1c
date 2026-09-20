// _ngtcp2_conn_write_connection_close_versioned @ 0x10047c5d4
__int64 __fastcall ngtcp2_conn_write_connection_close_versioned(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        _BYTE *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  sub_100475A34(a1);
  if ( *(_DWORD *)a7 == 1 )
    return ngtcp2_conn_write_application_close_pkt(
             a1,
             a2,
             a4,
             a5,
             a6,
             *(_QWORD *)(a7 + 8),
             *(_QWORD *)(a7 + 24),
             *(_QWORD *)(a7 + 32),
             a8);
  if ( *(_DWORD *)a7 )
    return 0;
  return ngtcp2_conn_write_connection_close_pkt(
           a1,
           a2,
           a4,
           a5,
           a6,
           *(_QWORD *)(a7 + 8),
           *(_QWORD *)(a7 + 24),
           *(_QWORD *)(a7 + 32),
           a8);
}
