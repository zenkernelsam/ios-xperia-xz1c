// -[DLWDoqSocket updateFlushTimer] @ 0x1001cfa34 size=0x84
void __cdecl -[DLWDoqSocket updateFlushTimer](DLWDoqSocket *self, SEL a2)
{
  __int64 expiry; // x0
  unsigned __int64 v4; // x20
  unsigned __int64 v5; // x21
  DLWDispatchTimer *v6; // x0
  DLWDispatchTimer *v7; // x19
  unsigned __int64 v8; // x2

  expiry = ngtcp2_conn_get_expiry(self->conn, a2);
  if ( expiry != -1 )
  {
    v4 = expiry;
    v5 = ngtcp2_system_timestamp(expiry);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket flushTimer](self, "flushTimer"));
    v7 = v6;
    v8 = v4 - v5;
    if ( v4 <= v5 )
      -[DLWDispatchTimer feed](v6, "feed", v8);
    else
      -[DLWDispatchTimer startAfterAdaptive:](v6, "startAfterAdaptive:", v8);
    objc_release(v7);
  }
}