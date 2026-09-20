// -[DLWQuicSocket updateFlushTimer] @ 0x10003e680
void __cdecl -[DLWQuicSocket updateFlushTimer](DLWQuicSocket *self, SEL a2)
{
  __int64 expiry; // x0
  unsigned __int64 v4; // x20
  unsigned __int64 v5; // x0
  int64_t v6; // x20
  dispatch_time_t v7; // x21

  expiry = ngtcp2_conn_get_expiry(self->conn, a2);
  if ( expiry != -1 )
  {
    v4 = expiry;
    v5 = ngtcp2_system_timestamp(expiry);
    if ( v4 <= v5 )
      v6 = 200000000;
    else
      v6 = v4 - v5;
    v7 = dispatch_time(0, v6);
    dispatch_source_set_timer(
      (dispatch_source_t)self->quicTimer,
      v7,
      0xFFFFFFFFFFFFFFFFLL,
      +[DLWDispatchTimer adaptiveLeewayForDelay:](&OBJC_CLASS___DLWDispatchTimer, "adaptiveLeewayForDelay:", v6));
  }
}
