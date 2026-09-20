// -[DLWKcpSession parseMuxBuffer:length:] @ 0x10016f7c0 size=0x860
void __cdecl -[DLWKcpSession parseMuxBuffer:length:](DLWKcpSession *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  unsigned __int64 v5; // x22
  unsigned __int8 *v6; // x21
  __int64 v7; // x23
  int v8; // w0
  unsigned __int64 v9; // x24
  NSMutableDictionary *v10; // x25
  NSNumber *v11; // x26
  NSData *v12; // x23
  DLWKcpSession *v13; // x0
  __int64 v14; // x2
  unsigned __int8 *v15; // x23
  unsigned __int64 v16; // x25
  __int64 v17; // x22
  __int64 v18; // x23
  __int64 v19; // x24
  DLWLogger *v20; // x23
  NSString *v21; // x22
  DLWMuxSessionDelegate *v22; // x23
  DLWMuxSessionDelegate *v23; // x25
  NSMutableDictionary *v24; // x25
  NSNumber *v25; // x27
  void *v26; // x26
  DLWLogger *v27; // x23
  NSString *v28; // x24
  DLWMuxSessionDelegate *v29; // x23
  NSMutableDictionary *v30; // x23
  NSNumber *v31; // x24
  DLWLogger *v32; // x23
  NSString *v33; // x24
  NSMutableDictionary *v34; // x20
  NSNumber *v35; // x21
  NSString *v36; // x23
  unsigned int v37; // w20
  void *v38; // x20
  NSString *v39; // x23
  NSString *v40; // x23

  if ( a4 )
  {
    v5 = a4;
    v6 = (unsigned __int8 *)a3;
    while ( 1 )
    {
      v7 = *v6;
      v8 = -[DLWKcpSession state](self, "state");
      if ( v8 > 3 )
        break;
      if ( v8 > 1 )
      {
        if ( v8 == 2 )
        {
          -[DLWKcpSession setChunkLength:](self, "setChunkLength:", v7);
          v13 = self;
          v14 = 3;
        }
        else
        {
          -[DLWKcpSession setChunkLength:](
            self,
            "setChunkLength:",
            -[DLWKcpSession chunkLength](self, "chunkLength") | (v7 << 8));
          v13 = self;
          v14 = 4;
        }
LABEL_36:
        -[DLWKcpSession setState:](v13, "setState:", v14);
        goto LABEL_37;
      }
      if ( v8 )
      {
        if ( v8 != 1 )
          goto LABEL_41;
        -[DLWKcpSession setState:](self, "setState:", 2);
        -[DLWKcpSession setCommand:](self, "setCommand:", v7);
        if ( (unsigned int)-[DLWKcpSession command](self, "command") >= 5 )
        {
          v39 = objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithFormat:](
                    &OBJC_CLASS___NSString,
                    "stringWithFormat:",
                    CFSTR("invalid smux command => %u"),
                    v7));
          -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v39);
          objc_release(v39);
          return;
        }
        goto LABEL_37;
      }
      if ( (unsigned int)v7 >= 3 )
      {
        v40 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("invalid smux version => %u"),
                  v7));
        -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v40);
        objc_release(v40);
        return;
      }
      v15 = v6 + 1;
      v16 = v5 - 8;
      if ( v5 < 8 )
        goto LABEL_38;
      v17 = *v15;
      if ( (unsigned int)v17 >= 5 )
      {
        v36 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("invalid smux command => %u"),
                  *v15));
        -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v36);
        goto LABEL_68;
      }
      v18 = *((unsigned __int16 *)v6 + 1);
      v19 = *((unsigned int *)v6 + 1);
      -[DLWKcpSession setState:](self, "setState:", 8);
      -[DLWKcpSession setCommand:](self, "setCommand:", v17);
      -[DLWKcpSession setChunkLength:](self, "setChunkLength:", v18);
      -[DLWMuxSession setStreamId:](self, "setStreamId:", v19);
      if ( !-[DLWKcpSession chunkLength](self, "chunkLength") )
      {
        -[DLWKcpSession setState:](self, "setState:", 0);
        if ( -[DLWKcpSession command](self, "command") == 1 )
        {
          if ( byte_100804E10 == 1 )
          {
            v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v20,
              "log:format:",
              3,
              CFSTR("kcp session <%@> fin stream id => %u"),
              v21,
              -[DLWMuxSession streamId](self, "streamId"));
            objc_release(v21);
            objc_release(v20);
          }
          v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
            v22,
            "muxSession:didDisconnectWithStreamId:",
            self,
            -[DLWMuxSession streamId](self, "streamId"));
          objc_release(v22);
        }
      }
      v15 = v6 + 8;
      v5 = v16;
LABEL_39:
      v6 = v15;
      if ( !v5 )
        goto LABEL_59;
    }
    if ( v8 <= 5 )
    {
      if ( v8 == 4 )
      {
        -[DLWMuxSession setStreamId:](self, "setStreamId:", v7);
        v13 = self;
        v14 = 5;
      }
      else
      {
        -[DLWMuxSession setStreamId:](
          self,
          "setStreamId:",
          -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 8));
        v13 = self;
        v14 = 6;
      }
      goto LABEL_36;
    }
    if ( v8 == 6 )
    {
      -[DLWMuxSession setStreamId:](
        self,
        "setStreamId:",
        -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 16));
      v13 = self;
      v14 = 7;
      goto LABEL_36;
    }
    if ( v8 != 7 )
    {
      if ( v8 == 8 )
      {
        v9 = v5;
        if ( v5 <= -[DLWKcpSession chunkLength](self, "chunkLength")
          || (v9 = -[DLWKcpSession chunkLength](self, "chunkLength")) != 0 )
        {
          if ( -[DLWKcpSession command](self, "command") == 4 )
          {
            v10 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
            v11 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedInt:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedInt:",
                      -[DLWMuxSession streamId](self, "streamId")));
            v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v11));
            objc_release(v11);
            objc_release(v10);
            if ( v12 )
            {
              -[NSData setPeerConsumed:](v12, "setPeerConsumed:", *(unsigned int *)v6);
              -[NSData setPeerWindow:](v12, "setPeerWindow:", *((unsigned int *)v6 + 1));
            }
          }
          else
          {
            v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v6, v9));
            v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
            -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
              v23,
              "muxSession:didReadData:withStreamId:",
              self,
              v12,
              -[DLWMuxSession streamId](self, "streamId"));
            objc_release(v23);
            if ( -[DLWKcpSession kcpVersion](self, "kcpVersion") == 2 )
            {
              v24 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
              v25 = objc_retainAutoreleasedReturnValue(
                      +[NSNumber numberWithUnsignedInt:](
                        &OBJC_CLASS___NSNumber,
                        "numberWithUnsignedInt:",
                        -[DLWMuxSession streamId](self, "streamId")));
              v26 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", v25));
              objc_release(v25);
              objc_release(v24);
              if ( v26 )
              {
                objc_msgSend(v26, "setNumRead:", (unsigned int)objc_msgSend(v26, "numRead") + (unsigned int)v9);
                objc_msgSend(v26, "setIncrement:", (unsigned int)objc_msgSend(v26, "increment") + (unsigned int)v9);
              }
              objc_release(v26);
            }
          }
          goto LABEL_55;
        }
        if ( -[DLWKcpSession command](self, "command") == 1 )
        {
          if ( -[DLWKcpSession kcpVersion](self, "kcpVersion") == 2 )
          {
            v30 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
            v31 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedInt:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedInt:",
                      -[DLWMuxSession streamId](self, "streamId")));
            -[NSMutableDictionary removeObjectForKey:](v30, "removeObjectForKey:", v31);
            objc_release(v31);
            objc_release(v30);
            if ( byte_100804E10 == 1 )
            {
              v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v33 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
              -[DLWLogger log:format:](
                v32,
                "log:format:",
                3,
                CFSTR("kcp session <%@> fin stream id => %u"),
                v33,
                -[DLWMuxSession streamId](self, "streamId"));
              objc_release(v33);
              objc_release(v32);
            }
          }
          v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[NSData muxSession:didDisconnectWithStreamId:](
            v12,
            "muxSession:didDisconnectWithStreamId:",
            self,
            -[DLWMuxSession streamId](self, "streamId"));
          v9 = 0;
LABEL_55:
          objc_release(v12);
        }
        else
        {
          v9 = 0;
        }
        v15 = &v6[v9];
        v5 -= v9;
        -[DLWKcpSession setChunkLength:](
          self,
          "setChunkLength:",
          (char *)-[DLWKcpSession chunkLength](self, "chunkLength") - v9);
        if ( !-[DLWKcpSession chunkLength](self, "chunkLength") )
          -[DLWKcpSession setState:](self, "setState:", 0);
        goto LABEL_39;
      }
LABEL_41:
      v15 = v6;
      goto LABEL_39;
    }
    -[DLWMuxSession setStreamId:](
      self,
      "setStreamId:",
      -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 24));
    if ( -[DLWKcpSession chunkLength](self, "chunkLength") )
    {
      v13 = self;
      v14 = 8;
      goto LABEL_36;
    }
    -[DLWKcpSession setState:](self, "setState:", 0);
    if ( -[DLWKcpSession command](self, "command") == 1 )
    {
      if ( byte_100804E10 == 1 )
      {
        v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v28 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v27,
          "log:format:",
          3,
          CFSTR("kcp session <%@> fin stream id => %u"),
          v28,
          -[DLWMuxSession streamId](self, "streamId"));
        objc_release(v28);
        objc_release(v27);
      }
      v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
        v29,
        "muxSession:didDisconnectWithStreamId:",
        self,
        -[DLWMuxSession streamId](self, "streamId"));
      objc_release(v29);
    }
LABEL_37:
    v15 = v6 + 1;
LABEL_38:
    --v5;
    goto LABEL_39;
  }
LABEL_59:
  if ( -[DLWKcpSession kcpVersion](self, "kcpVersion", a3) == 2 && !-[DLWKcpSession state](self, "state") )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
    v35 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInt:",
              -[DLWMuxSession streamId](self, "streamId")));
    v36 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v34, "objectForKeyedSubscript:", v35));
    objc_release(v35);
    objc_release(v34);
    if ( (unsigned int)-[NSString increment](v36, "increment") )
    {
      v37 = (unsigned int)-[NSString numRead](v36, "numRead");
      if ( v37 == (unsigned int)-[NSString increment](v36, "increment")
        || (unsigned int)-[NSString increment](v36, "increment") >= 0x100000 )
      {
        v38 = -[NSString numRead](v36, "numRead");
        -[NSString setIncrement:](v36, "setIncrement:", 0);
        -[DLWKcpSession kcpConsume:](self, "kcpConsume:", v38);
      }
    }
LABEL_68:
    objc_release(v36);
  }
}