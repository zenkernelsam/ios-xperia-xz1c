// _masque_quic_flush @ 0x10044a14c
__int64 __fastcall masque_quic_flush(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 result; // x0
  __int64 v6; // x2
  const char *v7; // x0
  __int64 v8; // [xsp+8h] [xbp-18h] BYREF

  if ( !a1 )
    return 4294967294LL;
  v3 = *(_QWORD *)(a1 + 528);
  if ( !v3 )
    return 4294967294LL;
  v8 = 0;
  result = ngtcp2_conn_write_pkt_versioned(v3, a1 + 616, 1, &v8, *(_QWORD *)(a1 + 968), *(_QWORD *)(a1 + 976), a2);
  if ( !result )
    return result;
  v6 = result;
  while ( (v6 & 0x8000000000000000LL) == 0 )
  {
    if ( ((*(__int64 (__fastcall **)(_QWORD, _QWORD))(a1 + 104))(*(_QWORD *)(a1 + 96), *(_QWORD *)(a1 + 968))
        & 0x80000000) != 0 )
      return 0xFFFFFFFFLL;
LABEL_9:
    result = ngtcp2_conn_write_pkt_versioned(
               *(_QWORD *)(a1 + 528),
               a1 + 616,
               1,
               &v8,
               *(_QWORD *)(a1 + 968),
               *(_QWORD *)(a1 + 976),
               a2);
    v6 = result;
    if ( !result )
      return result;
  }
  if ( v6 == -230 )
    goto LABEL_9;
  if ( *(_BYTE *)(a1 + 128) == 1 )
  {
    if ( *(_QWORD *)(a1 + 136) )
    {
      v7 = (const char *)ngtcp2_strerror(v6);
      masque_log_write(a1, 0, "masque quic: write packet failed: %s", v7);
    }
  }
  return 4294967291LL;
}
