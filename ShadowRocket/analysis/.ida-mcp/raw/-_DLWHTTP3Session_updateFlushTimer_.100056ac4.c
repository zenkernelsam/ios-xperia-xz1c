// -[DLWHTTP3Session updateFlushTimer] @ 0x100056ac4 size=0xcc
void __cdecl -[DLWHTTP3Session updateFlushTimer](DLWHTTP3Session *self, SEL a2)
{
  __int64 expiry; // x0
  unsigned __int64 v4; // x20
  unsigned __int64 v5; // x0
  bool v6; // cc
  unsigned __int64 v7; // x20
  unsigned __int64 v8; // x21
  DLWDispatchTimer *v9; // x19

  expiry = ngtcp2_conn_get_expiry(self->conn, a2);
  if ( expiry != -1 )
  {
    v4 = expiry;
    v5 = ngtcp2_system_timestamp(expiry);
    v6 = v4 > v5;
    v7 = v4 - v5;
    if ( v6 )
    {
      if ( v7 >= 0x989681 )
        v8 = +[DLWDispatchTimer adaptiveLeewayForDelay:](&OBJC_CLASS___DLWDispatchTimer, "adaptiveLeewayForDelay:", v7);
      else
        v8 = 0;
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session flushTimer](self, "flushTimer"));
      -[DLWDispatchTimer startAfter:interval:leeway:](v9, "startAfter:interval:leeway:", v7, -1, v8);
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session flushTimer](self, "flushTimer"));
      -[DLWDispatchTimer feed](v9, "feed");
    }
    objc_release(v9);
  }
}