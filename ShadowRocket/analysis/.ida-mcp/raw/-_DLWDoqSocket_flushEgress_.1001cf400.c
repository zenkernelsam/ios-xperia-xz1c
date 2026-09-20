// -[DLWDoqSocket flushEgress] @ 0x1001cf400 size=0x34c
void __cdecl -[DLWDoqSocket flushEgress](DLWDoqSocket *self, SEL a2)
{
  DLWDoqSocket *v2; // x19
  DLWDoqSocket *v3; // x20
  __int64 v4; // x21
  int v5; // w27
  __int64 v6; // x23
  DLWDoqSocket *v7; // x22
  int v8; // w8
  const __CFString *v9; // x2
  DLWDoqWritePacket *currentWrite; // x8
  NSString *v11; // x0
  NSString *v12; // x20
  int lastError; // w0
  __int64 v14; // [xsp+0h] [xbp-120h]
  int v15; // [xsp+24h] [xbp-FCh] BYREF
  __int64 v16; // [xsp+28h] [xbp-F8h] BYREF
  __int64 v17; // [xsp+30h] [xbp-F0h] BYREF
  __int64 v18; // [xsp+38h] [xbp-E8h] BYREF
  _BYTE v19[128]; // [xsp+40h] [xbp-E0h] BYREF

  v18 = -1;
  v16 = 0;
  if ( self->conn )
  {
    v2 = self;
    if ( (self->flags & 0x280) == 0 )
    {
      if ( self->ack.length != self->ack.offset )
        goto LABEL_35;
      v3 = 0;
      v4 = 0;
      while ( 1 )
      {
        if ( (v2->flags & 1) != 0 && v2->h3conn )
        {
          self = (DLWDoqSocket *)ngtcp2_conn_get_max_data_left(v2->conn);
          v15 = 0;
          if ( self )
          {
            self = (DLWDoqSocket *)nghttp3_conn_writev_stream(v2->h3conn, &v18, &v15, v19, 8);
            v3 = self;
            if ( ((unsigned __int64)self & 0x8000000000000000LL) != 0 )
            {
              v11 = +[NSString stringWithFormat:](
                      &OBJC_CLASS___NSString,
                      "stringWithFormat:",
                      CFSTR("nghttp3_conn_writev_stream returned error: %s"),
                      nghttp3_strerror(self));
              goto LABEL_38;
            }
            if ( v15 )
              v4 = 3;
            else
              v4 = 1;
            v5 = 1;
          }
          else
          {
            v5 = 0;
          }
        }
        else
        {
          v5 = 0;
          v15 = 0;
        }
        v6 = ngtcp2_system_timestamp(self);
        self = (DLWDoqSocket *)ngtcp2_conn_writev_stream_versioned(
                                 v2->conn,
                                 0,
                                 1,
                                 &v16,
                                 v2->wbuf,
                                 1200,
                                 &v17,
                                 v4,
                                 v18,
                                 v19,
                                 v3,
                                 v6);
        if ( !self )
        {
          ngtcp2_conn_update_pkt_tx_time(v2->conn, v6);
          goto LABEL_35;
        }
        v7 = self;
        if ( v17 >= 0 )
          v8 = v5;
        else
          v8 = 0;
        if ( v8 == 1 )
        {
          v2->ack.length += v17;
          self = (DLWDoqSocket *)nghttp3_conn_add_write_offset(v2->h3conn);
          if ( (_DWORD)self )
          {
            v14 = nghttp3_strerror(self);
            v9 = CFSTR("nghttp3_conn_add_write_offset returned error: %s");
LABEL_37:
            v11 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", v9, v14);
LABEL_38:
            v12 = objc_retainAutoreleasedReturnValue(v11);
LABEL_39:
            -[DLWDoqSocket closeWithReason:](v2, "closeWithReason:", v12);
            objc_release(v12);
            return;
          }
        }
        if ( (__int64)v7 >= 1 )
          break;
        if ( (v5 & 1) == 0 )
          goto LABEL_28;
        if ( v7 != (DLWDoqSocket *)-230LL )
        {
          if ( v7 == (DLWDoqSocket *)-219LL )
          {
            self = (DLWDoqSocket *)nghttp3_conn_shutdown_stream_write(v2->h3conn, v18);
          }
          else
          {
            if ( v7 != (DLWDoqSocket *)-208LL )
            {
LABEL_28:
              v14 = ngtcp2_strerror(v7);
              v9 = CFSTR("ngtcp2_conn_writev_stream returned error: %s");
              goto LABEL_37;
            }
            self = (DLWDoqSocket *)nghttp3_conn_block_stream(v2->h3conn, v18);
          }
        }
      }
      ngtcp2_conn_update_pkt_tx_time(v2->conn, v6);
      if ( v15 )
      {
        currentWrite = v2->currentWrite;
        if ( currentWrite )
        {
          if ( currentWrite->streamId == v18 )
            v2->currentWrite->bytesDone = -[NSData length](currentWrite->buffer, "length");
        }
      }
      if ( -[DLWDoqSocket sendBytes:length:ecn:](v2, "sendBytes:length:ecn:", v2->wbuf, v7, (unsigned __int8)v16) )
      {
LABEL_35:
        -[DLWDoqSocket updateFlushTimer](v2, "updateFlushTimer");
        return;
      }
      lastError = v2->lastError;
      if ( lastError )
      {
        v12 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("sendmsg returned error: %s"),
                  strerror(lastError)));
        v2->lastError = 0;
        goto LABEL_39;
      }
    }
  }
}