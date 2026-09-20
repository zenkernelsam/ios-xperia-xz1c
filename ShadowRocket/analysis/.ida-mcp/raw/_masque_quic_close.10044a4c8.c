// _masque_quic_close @ 0x10044a4c8
__int64 __fastcall masque_quic_close(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  __int64 v7; // [xsp+8h] [xbp-638h] BYREF
  _BYTE v8[44]; // [xsp+10h] [xbp-630h] BYREF
  _BYTE v9[1500]; // [xsp+3Ch] [xbp-604h] BYREF

  if ( !a1 || !*(_QWORD *)(a1 + 528) )
    return 4294967294LL;
  ngtcp2_ccerr_set_application_error(v8, a2, 0, 0);
  v7 = 0;
  v5 = ngtcp2_conn_write_connection_close_versioned(*(_QWORD *)(a1 + 528), a1 + 616, 1, &v7, v9, 1500, v8, a3);
  if ( v5 >= 1 )
    (*(void (__fastcall **)(_QWORD, _BYTE *, __int64))(a1 + 104))(*(_QWORD *)(a1 + 96), v9, v5);
  return 0;
}
