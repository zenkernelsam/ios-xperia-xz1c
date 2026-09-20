// -[DLWDoqSocket sendQuicQuery] @ 0x1001ceeb4 size=0x334
bool __cdecl -[DLWDoqSocket sendQuicQuery](DLWDoqSocket *self, SEL a2)
{
  DLWDoqWritePacket *currentWrite; // x21
  ngtcp2_vec *v4; // x21
  __int64 v5; // x20
  __int64 v6; // x0
  __int64 v7; // x21
  __int64 v8; // x8
  doq_request_s *v9; // x0
  doq_request_s *v10; // x20
  doq_request_s *doqhead; // x9
  NSString *v13; // x0
  __int64 v14; // x0
  __int64 v15; // x21
  DLWLogger *v16; // x22
  doq_request_s *v17; // x10
  doq_request_s *var1; // x9
  doq_request_s *var0; // x11
  NSString *v20; // x20
  __int64 v21; // [xsp+20h] [xbp-70h] BYREF
  signed __int64 streamId; // [xsp+28h] [xbp-68h] BYREF
  __int64 v23; // [xsp+30h] [xbp-60h] BYREF
  __int64 v24; // [xsp+38h] [xbp-58h] BYREF

  v23 = 0;
  v24 = 0;
  currentWrite = self->currentWrite;
  streamId = currentWrite->streamId;
  if ( streamId != -1 )
    goto LABEL_2;
  if ( currentWrite->prefix )
  {
    v9 = (doq_request_s *)calloc(1u, 0x22u);
    v10 = v9;
    v9->var5 = currentWrite->queryId;
    doqhead = self->doqhead;
    if ( doqhead )
    {
      v9->var1 = doqhead->var1;
      doqhead->var1->var0 = v9;
      self->doqhead->var1 = v9;
      v9->var0 = 0;
    }
    else
    {
      self->doqhead = v9;
      v9->var1 = v9;
    }
  }
  else
  {
    v10 = 0;
  }
  v14 = ngtcp2_conn_open_bidi_stream(self->conn, &streamId, v10);
  if ( !(_DWORD)v14 )
  {
    self->currentWrite->streamId = streamId;
LABEL_2:
    -[DLWDoqSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    while ( 1 )
    {
      v4 = -[DLWDoqWritePacket readv:](self->currentWrite, "readv:", &v21);
      v5 = ngtcp2_system_timestamp(v4);
      v23 = 0;
      v6 = ngtcp2_conn_writev_stream_versioned(
             self->conn,
             0,
             1,
             &v24,
             self->wbuf,
             1200,
             &v23,
             2 * (unsigned int)(v4 != 0),
             streamId,
             v4,
             v21,
             v5);
      v7 = v6;
      v8 = v23;
      if ( v23 >= 1 )
      {
        self->ack.length += v23;
        self->currentWrite->bytesDone += v8;
      }
      if ( !v6 )
        break;
      if ( v6 >= 1 )
      {
        ngtcp2_conn_update_pkt_tx_time(self->conn, v5);
        if ( !-[DLWDoqSocket sendBytes:length:ecn:](self, "sendBytes:length:ecn:", self->wbuf, v7, (unsigned __int8)v24) )
          return 0;
        goto LABEL_14;
      }
      if ( v6 != -230 )
      {
        v13 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
                ngtcp2_strerror(v6));
        goto LABEL_34;
      }
      streamId = -1;
    }
    ngtcp2_conn_update_pkt_tx_time(self->conn, v5);
LABEL_14:
    -[DLWDoqSocket updateFlushTimer](self, "updateFlushTimer");
    return 1;
  }
  v15 = v14;
  if ( byte_100804E10 == 1 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v16,
      "log:format:",
      3,
      CFSTR("dns over quic can't create new stream => %s"),
      ngtcp2_strerror(v15));
    objc_release(v16);
  }
  if ( v10 )
  {
    v17 = self->doqhead;
    if ( !v17 )
      sub_100521DCC();
    var1 = v10->var1;
    if ( !var1 )
      sub_100521DA4();
    if ( var1 == v10 )
    {
      self->doqhead = 0;
    }
    else
    {
      var0 = v10->var0;
      if ( v10 == v17 )
      {
        var0->var1 = var1;
        self->doqhead = var0;
      }
      else
      {
        var1->var0 = var0;
        if ( v10->var0 )
          v10->var0->var1 = var1;
        else
          self->doqhead->var1 = var1;
      }
    }
    sub_1001CAC84(v10);
  }
  v13 = +[NSString stringWithFormat:](
          &OBJC_CLASS___NSString,
          "stringWithFormat:",
          CFSTR("ngtcp2_conn_open_bidi_stream returned error: %s"),
          ngtcp2_strerror(v15));
LABEL_34:
  v20 = objc_retainAutoreleasedReturnValue(v13);
  -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v20);
  objc_release(v20);
  return 0;
}