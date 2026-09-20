// -[DLWTUICSession doWriteUniDataWithSocket:] @ 0x100097120 size=0x30c
void __cdecl -[DLWTUICSession doWriteUniDataWithSocket:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 streamId; // x22
  NSNumber *v6; // x21
  NSMutableDictionary *v7; // x24
  DLWTUICMapItem *v8; // x23
  bool v9; // zf
  NSMutableDictionary *v10; // x24
  NSNumber *v11; // x25
  DLWTUICMapItem *v12; // x0
  DLWTUICMapItem *v13; // x24
  NSMutableDictionary *v14; // x23
  __int64 v15; // x0
  __int64 v16; // x24
  DLWLogger *v17; // x25
  NSString *v18; // x26
  DLWLogger *v19; // x24
  NSString *v20; // x25
  unsigned __int16 v21; // [xsp+22h] [xbp-4Eh] BYREF
  unsigned int v22; // [xsp+24h] [xbp-4Ch] BYREF
  __int64 v23; // [xsp+28h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  v23 = -1;
  streamId = self->currentWrite->streamId;
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
  objc_release(v7);
  if ( self->currentWrite->number )
    v9 = v8 == 0;
  else
    v9 = 1;
  if ( v9 )
  {
    v22 = 0;
    if ( -[DLWTUICSession version](self, "version") == 4 )
    {
      -[NSData getBytes:range:](self->currentWrite->buffer, "getBytes:range:", &v22, 2, 4);
    }
    else
    {
      v21 = 0;
      -[NSData getBytes:range:](self->currentWrite->buffer, "getBytes:range:", &v21, 2, 2);
      v22 = v21;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession smap](self, "smap"));
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v22));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v10, "setObject:forKeyedSubscript:", v6, v11);
    objc_release(v11);
    objc_release(v10);
    v12 = objc_alloc(&OBJC_CLASS___DLWTUICMapItem);
    v13 = -[DLWTUICMapItem initWithStreamId:sessionId:datagram:](
            v12,
            "initWithStreamId:sessionId:datagram:",
            streamId,
            v22,
            0);
    objc_release(v8);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v13, v6);
    objc_release(v14);
    v8 = v13;
  }
  v15 = ngtcp2_conn_open_uni_stream(self->conn, &v23, 0);
  if ( (_DWORD)v15 )
  {
    if ( byte_100804E10 == 1 )
    {
      v16 = v15;
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        0,
        CFSTR("tuic session <%@> ngtcp2_conn_open_uni_stream => %s"),
        v18,
        ngtcp2_strerror(v16));
      objc_release(v18);
      objc_release(v17);
    }
    -[DLWTUICSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", streamId);
  }
  else if ( v23 != -1 )
  {
    v8->streamId = v23;
    ngtcp2_conn_set_stream_user_data(self->conn);
    if ( byte_100804E10 == 1 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v19,
        "log:format:",
        3,
        CFSTR("tuic session <%@> open uni stream %u => %lld"),
        v20,
        streamId,
        v23);
      objc_release(v20);
      objc_release(v19);
    }
    -[DLWTUICSession doWriteQuicDataWithItem:datagram:socket:](
      self,
      "doWriteQuicDataWithItem:datagram:socket:",
      v8,
      0,
      v4);
  }
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
}