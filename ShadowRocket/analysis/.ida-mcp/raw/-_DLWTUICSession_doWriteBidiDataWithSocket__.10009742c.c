// -[DLWTUICSession doWriteBidiDataWithSocket:] @ 0x10009742c size=0x484
void __cdecl -[DLWTUICSession doWriteBidiDataWithSocket:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 streamId; // x22
  NSNumber *v6; // x20
  NSMutableDictionary *v7; // x24
  DLWTUICMapItem *v8; // x23
  DLWTUICWritePacket *currentWrite; // x8
  unsigned int v10; // w0
  _BOOL8 v11; // x3
  __int64 v12; // x23
  char *v13; // x27
  NSMutableDictionary *v14; // x23
  NSNumber *v15; // x24
  DLWLogger *v16; // x23
  NSString *v17; // x24
  __int64 v18; // x22
  DLWTUICSession *v19; // x0
  DLWTUICMapItem *v20; // x2
  tuic_stream_ctx_t *v21; // x23
  bool v22; // w8
  tuic_stream_ctx_t *head; // x8
  tuic_stream_ctx_t *var1; // x8
  tuic_stream_ctx_t *v25; // x8
  __int64 v26; // x0
  tuic_stream_ctx_t *v27; // x9
  tuic_stream_ctx_t *v28; // x8
  __int64 v29; // x24
  tuic_stream_ctx_t *var0; // x10
  tuic_stream_ctx_t *v31; // x9
  DLWLogger *v32; // x23
  NSString *v33; // x24
  DLWTUICMapItem *v34; // x0
  NSMutableDictionary *v35; // x24
  DLWLogger *v36; // x23
  NSString *v37; // x25
  __int64 v38; // [xsp+20h] [xbp-60h] BYREF
  unsigned int v39; // [xsp+2Ch] [xbp-54h] BYREF

  v4 = objc_retain(a3);
  streamId = self->currentWrite->streamId;
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
  objc_release(v7);
  currentWrite = self->currentWrite;
  if ( currentWrite->datagram )
  {
    v10 = -[DLWTUICSession version](self, "version");
    v11 = v10 != 0;
    self->currentWrite->skiping = v11;
    if ( !v8 )
    {
      v39 = 0;
      v38 = -1;
      if ( v10 )
      {
        if ( -[DLWTUICSession version](self, "version") == 4 )
          v12 = 4;
        else
          v12 = 2;
        v13 = (char *)-[DLWTUICSession datagramId](self, "datagramId") + 4;
        v38 = (__int64)v13;
        -[NSData getBytes:range:](self->currentWrite->buffer, "getBytes:range:", &v39, 2, v12);
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession smap](self, "smap"));
        v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v39));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v6, v15);
        objc_release(v15);
        objc_release(v14);
        if ( byte_100804E10 == 1 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v16,
            "log:format:",
            3,
            CFSTR("tuic session <%@> open uni datagram %u => %lld"),
            v17,
            streamId,
            v13);
          objc_release(v17);
          objc_release(v16);
        }
        if ( v13 != (char *)-1LL )
        {
          v18 = 1;
LABEL_33:
          v34 = objc_alloc(&OBJC_CLASS___DLWTUICMapItem);
          v8 = -[DLWTUICMapItem initWithStreamId:sessionId:datagram:](
                 v34,
                 "initWithStreamId:sessionId:datagram:",
                 v38,
                 v39,
                 v18);
          v35 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v35, "setObject:forKeyedSubscript:", v8, v6);
          objc_release(v35);
          v19 = self;
          v20 = v8;
          v11 = v18;
          goto LABEL_13;
        }
        goto LABEL_39;
      }
LABEL_15:
      v21 = (tuic_stream_ctx_t *)malloc(0x16u);
      v21->var2 = streamId;
      v22 = -[DLWTUICSession version](self, "version") == 5 || -[DLWTUICSession version](self, "version") == 0;
      v21->var3 = v22;
      v21->var4 = self->currentWrite->datagram;
      head = self->head;
      if ( head )
      {
        var1 = head->var1;
        v21->var1 = var1;
        var1->var0 = v21;
        v25 = self->head;
      }
      else
      {
        self->head = v21;
        v25 = v21;
      }
      v25->var1 = v21;
      v21->var0 = 0;
      v26 = ngtcp2_conn_open_bidi_stream(self->conn, &v38, v21);
      if ( (_DWORD)v26 )
      {
        v27 = self->head;
        if ( !v27 )
          sub_1005211BC();
        v28 = v21->var1;
        if ( !v28 )
          sub_100521194();
        v29 = v26;
        if ( v28 == v21 )
        {
          self->head = 0;
        }
        else
        {
          var0 = v21->var0;
          if ( v21 == v27 )
          {
            var0->var1 = v28;
            self->head = var0;
          }
          else
          {
            v28->var0 = var0;
            v31 = v21->var0;
            if ( !v21->var0 )
              v31 = self->head;
            v31->var1 = v28;
          }
        }
        free(v21);
        if ( byte_100804E10 == 1 )
        {
          v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v36,
            "log:format:",
            0,
            CFSTR("tuic session <%@> ngtcp2_conn_open_bidi_stream => %s"),
            v37,
            ngtcp2_strerror(v29));
          objc_release(v37);
          objc_release(v36);
        }
        -[DLWTUICSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", streamId);
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v33 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v32,
            "log:format:",
            3,
            CFSTR("tuic session <%@> open bidi stream %u => %lld"),
            v33,
            streamId,
            v38);
          objc_release(v33);
          objc_release(v32);
        }
        if ( v38 != -1 )
        {
          v18 = 0;
          goto LABEL_33;
        }
      }
LABEL_39:
      v8 = 0;
      goto LABEL_40;
    }
  }
  else
  {
    v11 = 0;
    currentWrite->skiping = 0;
    if ( !v8 )
    {
      v39 = 0;
      v38 = -1;
      goto LABEL_15;
    }
  }
  v19 = self;
  v20 = v8;
LABEL_13:
  -[DLWTUICSession doWriteQuicDataWithItem:datagram:socket:](
    v19,
    "doWriteQuicDataWithItem:datagram:socket:",
    v20,
    v11,
    v4);
LABEL_40:
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
}