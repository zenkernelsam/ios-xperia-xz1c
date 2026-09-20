// -[DLWHysteriaSession updateFlushTimer] @ 0x1001a1810 size=0x13c
void __cdecl -[DLWHysteriaSession updateFlushTimer](DLWHysteriaSession *self, SEL a2)
{
  unsigned __int64 expiry; // x20
  unsigned __int64 v4; // x0
  __int64 v5; // x10
  unsigned __int64 v6; // x20
  unsigned __int64 v7; // x21
  DLWDispatchTimer *v8; // x0
  DLWDispatchTimer *v9; // x19
  NSData *pendingDatagram; // x20
  __int64 v11; // x2
  unsigned __int64 v12; // x4

  expiry = ngtcp2_conn_get_expiry(self->conn, a2);
  v4 = ngtcp2_system_timestamp(expiry);
  if ( expiry != -1 )
  {
    if ( expiry > v4 )
    {
      v5 = 1000000;
      if ( expiry - v4 < 0xF4240 )
        v5 = expiry - v4;
      if ( self->pendingDatagram )
        v6 = v5;
      else
        v6 = expiry - v4;
      if ( v6 >= 0x989681 )
        v7 = +[DLWDispatchTimer adaptiveLeewayForDelay:](&OBJC_CLASS___DLWDispatchTimer, "adaptiveLeewayForDelay:", v6);
      else
        v7 = 0;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession flushTimer](self, "flushTimer"));
      v9 = v8;
      v11 = v6;
      v12 = v7;
      goto LABEL_16;
    }
    pendingDatagram = self->pendingDatagram;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession flushTimer](self, "flushTimer"));
    v9 = v8;
    if ( !pendingDatagram )
    {
      -[DLWDispatchTimer feed](v8, "feed");
      goto LABEL_17;
    }
LABEL_13:
    v11 = 1000000;
    v12 = 0;
LABEL_16:
    -[DLWDispatchTimer startAfter:interval:leeway:](v8, "startAfter:interval:leeway:", v11, -1, v12);
LABEL_17:
    objc_release(v9);
    return;
  }
  if ( self->pendingDatagram )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession flushTimer](self, "flushTimer"));
    v9 = v8;
    goto LABEL_13;
  }
}