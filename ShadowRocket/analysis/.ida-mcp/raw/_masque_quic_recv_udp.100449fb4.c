// _masque_quic_recv_udp @ 0x100449fb4
__int64 __fastcall masque_quic_recv_udp(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0
  __int64 v6; // x8
  const char *v7; // x0
  __int64 v8; // [xsp+8h] [xbp-18h] BYREF

  if ( !a1 )
    return 4294967294LL;
  result = 4294967294LL;
  if ( a3 )
  {
    if ( a2 )
    {
      v6 = *(_QWORD *)(a1 + 528);
      if ( v6 )
      {
        v8 = 0;
        result = ngtcp2_conn_read_pkt_versioned(v6, a1 + 616, 1, &v8, a2, a3, a4);
        if ( (_DWORD)result )
        {
          if ( (result & 0xFFFFFFFE) == 0xFFFFFF20 )
          {
            masque_set_state(a1, 6);
            return 0;
          }
          else
          {
            if ( *(_BYTE *)(a1 + 128) == 1 )
            {
              if ( *(_QWORD *)(a1 + 136) )
              {
                v7 = (const char *)ngtcp2_strerror(result);
                masque_log_write(a1, 0, "masque quic: read packet failed: %s", v7);
              }
            }
            return 4294967291LL;
          }
        }
      }
    }
  }
  return result;
}
