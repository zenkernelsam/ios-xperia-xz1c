// -[DLWHTTP3Session doWriteData] @ 0x1000582a0 size=0x16c
void __cdecl -[DLWHTTP3Session doWriteData](DLWHTTP3Session *self, SEL a2)
{
  __int64 streamId; // x19
  NSMutableDictionary *v4; // x21
  NSNumber *v5; // x22
  void *v6; // x19
  __int64 v7; // x0
  DLWDispatchUDPSocket *v8; // x20
  DLWDispatchUDPSocket *v9; // x0
  DLWHTTP3WritePacket *currentWrite; // x0
  __int64 v11; // x21
  NSString *v12; // x22

  streamId = self->currentWrite->streamId;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTPSession map](self, "map"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
  objc_release(v5);
  objc_release(v4);
  if ( v6 )
  {
    v7 = nghttp3_conn_resume_stream(self->h3conn, objc_msgSend(v6, "longLongValue"));
    if ( (v7 & 0x80000000) != 0 )
    {
      v11 = v7;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWHTTPSession closeWithReason:](
        self,
        "closeWithReason:",
        CFSTR("http3 session <%@> resume stream error: %s"),
        v12,
        ngtcp2_strerror(v11));
      v9 = (DLWDispatchUDPSocket *)v12;
      goto LABEL_7;
    }
    -[DLWHTTP3Session flushEgress](self, "flushEgress");
    if ( self->currentWrite )
    {
      self->flags |= 0x20u;
      -[DLWHTTP3Session updateFlushTimer](self, "updateFlushTimer");
      -[DLWHTTP3Session updateAdjustTimer](self, "updateAdjustTimer");
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
      -[DLWDispatchUDPSocket suspendWriteSource](v8, "suspendWriteSource");
      v9 = v8;
LABEL_7:
      objc_release(v9);
    }
  }
  else
  {
    currentWrite = self->currentWrite;
    self->currentWrite = 0;
    objc_release(currentWrite);
    -[DLWHTTP3Session maybeDequeueWrite](self, "maybeDequeueWrite");
  }
  objc_release(v6);
}