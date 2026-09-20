// -[DLWDoqSocket sendHTTP3Query] @ 0x1001ceaa4 size=0x410
bool __cdecl -[DLWDoqSocket sendHTTP3Query](DLWDoqSocket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x21
  __int64 v5; // x20
  __int64 v6; // x22
  __int64 v7; // x0
  __int64 v8; // x21
  __int64 v9; // x0
  NSString *v10; // x0
  __int64 v11; // x0
  DLWDNSServer *v12; // x20
  unsigned int v13; // w21
  DLWLogger *v14; // x20
  id v15; // x22
  unsigned int lastError; // w0
  NSString *v17; // x20
  unsigned int v19; // [xsp+34h] [xbp-FCh] BYREF
  __int64 v20; // [xsp+38h] [xbp-F8h] BYREF
  __int64 v21; // [xsp+40h] [xbp-F0h] BYREF
  signed __int64 streamId; // [xsp+48h] [xbp-E8h] BYREF
  _BYTE v23[128]; // [xsp+50h] [xbp-E0h] BYREF

  streamId = -1;
  v20 = 0;
  if ( self->currentWrite->streamId == -1 )
  {
    v11 = ngtcp2_conn_open_bidi_stream(self->conn, &streamId, 0);
    if ( (_DWORD)v11 )
    {
      v10 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_open_bidi_stream returned error: %s"),
              ngtcp2_strerror(v11));
      goto LABEL_38;
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v13 = -[DLWDNSServer isPOST](v12, "isPOST");
    objc_release(v12);
    if ( v13 )
    {
      if ( !-[DLWDoqSocket sendHTTP3PostQuery:](self, "sendHTTP3PostQuery:", streamId) )
      {
LABEL_40:
        LOBYTE(lastError) = 0;
        return lastError;
      }
    }
    else
    {
      lastError = -[DLWDoqSocket sendHTTP3GetQuery:](self, "sendHTTP3GetQuery:", streamId);
      if ( !lastError )
        return lastError;
    }
    self->currentWrite->streamId = streamId;
  }
  else
  {
    streamId = self->currentWrite->streamId;
  }
  -[DLWDoqSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v19 = 0;
  v3 = nghttp3_conn_writev_stream(self->h3conn, &streamId, &v19, v23, 8);
  v4 = v3;
  if ( v3 < 0 )
  {
LABEL_19:
    v10 = +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("nghttp3_conn_writev_stream returned error: %s"),
            nghttp3_strerror(v4));
    goto LABEL_38;
  }
  LODWORD(v5) = 1;
  while ( 1 )
  {
    if ( v19 )
      v5 = 2;
    else
      v5 = (unsigned int)v5;
    v6 = ngtcp2_system_timestamp(v3);
    v7 = ngtcp2_conn_writev_stream_versioned(self->conn, 0, 1, &v20, self->wbuf, 1200, &v21, v5, streamId, v23, v4, v6);
    if ( !v7 )
    {
      ngtcp2_conn_update_pkt_tx_time(self->conn, v6);
LABEL_31:
      -[DLWDoqSocket updateFlushTimer](self, "updateFlushTimer");
      LOBYTE(lastError) = 1;
      return lastError;
    }
    v8 = v7;
    if ( (v21 & 0x8000000000000000LL) == 0 )
    {
      self->ack.length += v21;
      v9 = nghttp3_conn_add_write_offset(self->h3conn);
      if ( (_DWORD)v9 )
      {
        v10 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("nghttp3_conn_add_write_offset returned error: %s"),
                nghttp3_strerror(v9));
        goto LABEL_38;
      }
    }
    if ( v8 >= 1 )
      break;
    switch ( v8 )
    {
      case -230LL:
        streamId = -1;
        LODWORD(v5) = v5 & 0xFFFFFFFE;
        break;
      case -219LL:
        nghttp3_conn_shutdown_stream_write(self->h3conn, streamId);
        break;
      case -208LL:
        nghttp3_conn_block_stream(self->h3conn, streamId);
        break;
      default:
        v10 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
                ngtcp2_strerror(v8));
LABEL_38:
        v17 = objc_retainAutoreleasedReturnValue(v10);
        goto LABEL_39;
    }
    v19 = 0;
    v3 = nghttp3_conn_writev_stream(self->h3conn, &streamId, &v19, v23, 8);
    v4 = v3;
    if ( v3 < 0 )
      goto LABEL_19;
  }
  ngtcp2_conn_update_pkt_tx_time(self->conn, v6);
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](
      v14,
      "log:format:",
      3,
      CFSTR("dns over quic %@ flush stream <%lld> bytes <%ld > fin <%d>"),
      v15,
      streamId,
      v8,
      v19);
    objc_release(v15);
    objc_release(v14);
  }
  if ( v19 )
  {
    streamId = -1;
    self->currentWrite->bytesDone = -[NSData length](self->currentWrite->buffer, "length");
  }
  if ( -[DLWDoqSocket sendBytes:length:ecn:](self, "sendBytes:length:ecn:", self->wbuf, v8, (unsigned __int8)v20) )
    goto LABEL_31;
  lastError = self->lastError;
  if ( lastError )
  {
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("sendmsg returned error: %s"),
              strerror(lastError)));
    self->lastError = 0;
LABEL_39:
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v17);
    objc_release(v17);
    goto LABEL_40;
  }
  return lastError;
}