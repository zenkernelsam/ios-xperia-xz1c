// -[DLWAnyTLSSession handleMessageWithBuffer:length:] @ 0x10004a978 size=0x668
void __cdecl -[DLWAnyTLSSession handleMessageWithBuffer:length:](
        DLWAnyTLSSession *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  __int64 chunkLength; // x24
  NSMutableData *v8; // x0
  NSMutableData *v9; // x22
  NSMutableData *v10; // x22
  NSMutableData *v11; // x25
  NSMutableData *v12; // x22
  NSMutableData *v13; // x20
  unsigned int cmd; // w8
  DLWAnyTLSPadding *v15; // x21
  DLWMuxSessionDelegate *v16; // x21
  NSString *v17; // x20
  DLWLogger *v18; // x21
  NSString *v19; // x22
  DLWLogger *v20; // x21
  NSString *v21; // x22
  DLWMuxSessionDelegate *v22; // x0
  const __CFString *v23; // x2
  DLWMuxSessionDelegate *v24; // x0
  DLWLogger *v25; // x21
  NSString *v26; // x22
  void *v27; // x22
  void *v28; // x0
  void *v29; // x26
  __int64 v30; // x21
  void *i; // x19
  void *v32; // x23
  void *v33; // x27
  unsigned int v34; // w28
  void *v35; // x24
  DLWLogger *v36; // x24
  NSString *v37; // x25
  DLWMuxSessionDelegate *v38; // [xsp+20h] [xbp-130h]
  NSMutableData *v39; // [xsp+28h] [xbp-128h]
  __int128 v40; // [xsp+30h] [xbp-120h] BYREF
  __int128 v41; // [xsp+40h] [xbp-110h]
  __int128 v42; // [xsp+50h] [xbp-100h]
  __int128 v43; // [xsp+60h] [xbp-F0h]
  _BYTE v44[128]; // [xsp+70h] [xbp-E0h] BYREF

  chunkLength = self->chunkLength;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession message](self, "message"));
  v9 = v8;
  if ( chunkLength == a4 )
  {
    objc_release(v8);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession message](self, "message"));
      -[NSMutableData appendBytes:length:](v10, "appendBytes:length:", a3, a4);
      objc_release(v10);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession message](self, "message"));
      -[DLWAnyTLSSession setMessage:](self, "setMessage:", 0);
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    }
    cmd = self->cmd;
    if ( cmd > 6 )
    {
      if ( cmd == 10 )
      {
        if ( byte_100804E10 == 1 )
        {
          v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v25,
            "log:format:",
            3,
            CFSTR("anytls session <%@> server settings => %.*s"),
            v26,
            -[NSMutableData length](v11, "length"),
            -[NSMutableData bytes](objc_retainAutorelease(v11), "bytes"));
          objc_release(v26);
          objc_release(v25);
        }
        v24 = (DLWMuxSessionDelegate *)objc_msgSend(
                                         objc_alloc((Class)&OBJC_CLASS___NSString),
                                         "initWithData:encoding:",
                                         v11,
                                         4);
        if ( v24 )
        {
          v38 = v24;
          v39 = v11;
          v40 = 0u;
          v41 = 0u;
          v42 = 0u;
          v43 = 0u;
          v27 = objc_retain(
                  objc_retainAutoreleasedReturnValue(
                    -[DLWMuxSessionDelegate componentsSeparatedByString:](
                      v24,
                      "componentsSeparatedByString:",
                      CFSTR("\n"))));
          v28 = objc_msgSend(v27, "countByEnumeratingWithState:objects:count:", &v40, v44, 16);
          if ( v28 )
          {
            v29 = v28;
            v30 = *(_QWORD *)v41;
            while ( 2 )
            {
              for ( i = 0; i != v29; i = (char *)i + 1 )
              {
                if ( *(_QWORD *)v41 != v30 )
                  objc_enumerationMutation(v27);
                v32 = objc_retainAutoreleasedReturnValue(
                        objc_msgSend(
                          *(id *)(*((_QWORD *)&v40 + 1) + 8LL * (_QWORD)i),
                          "componentsSeparatedByString:",
                          CFSTR("=")));
                if ( objc_msgSend(v32, "count") == (void *)2 )
                {
                  v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "objectAtIndexedSubscript:", 0));
                  v34 = (unsigned int)objc_msgSend(v33, "isEqualToString:", CFSTR("v"));
                  objc_release(v33);
                  if ( v34 )
                  {
                    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "objectAtIndexedSubscript:", 1));
                    self->peerVersion = (unsigned __int8)objc_msgSend(v35, "intValue");
                    objc_release(v35);
                    if ( byte_100804E10 == 1 )
                    {
                      v36 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
                      -[DLWLogger log:format:](
                        v36,
                        "log:format:",
                        3,
                        CFSTR("anytls session <%@> peer version => %d"),
                        v37,
                        self->peerVersion);
                      objc_release(v37);
                      objc_release(v36);
                    }
                    objc_release(v32);
                    goto LABEL_43;
                  }
                }
                objc_release(v32);
              }
              v29 = objc_msgSend(v27, "countByEnumeratingWithState:objects:count:", &v40, v44, 16);
              if ( v29 )
                continue;
              break;
            }
          }
LABEL_43:
          objc_release(v27);
          objc_release(v27);
          v24 = v38;
          v11 = v39;
        }
        goto LABEL_25;
      }
      if ( cmd != 7 )
      {
LABEL_26:
        objc_release(v11);
        return;
      }
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v18,
          "log:format:",
          3,
          CFSTR("anytls session <%@> stream id %u ack error => %.*s"),
          v19,
          self->streamId,
          -[NSMutableData length](v11, "length"),
          -[NSMutableData bytes](objc_retainAutorelease(v11), "bytes"));
        objc_release(v19);
        objc_release(v18);
      }
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
        v16,
        "muxSession:didDisconnectWithStreamId:",
        self,
        self->streamId);
    }
    else if ( cmd == 5 )
    {
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v20,
          "log:format:",
          3,
          CFSTR("anytls session <%@> stream id %u alert => %.*s"),
          v21,
          self->streamId,
          -[NSMutableData length](v11, "length"),
          -[NSMutableData bytes](objc_retainAutorelease(v11), "bytes"));
        objc_release(v21);
        objc_release(v20);
      }
      v22 = (DLWMuxSessionDelegate *)objc_msgSend(
                                       objc_alloc((Class)&OBJC_CLASS___NSString),
                                       "initWithData:encoding:",
                                       v11,
                                       4);
      v16 = v22;
      if ( v22 )
        v23 = (const __CFString *)v22;
      else
        v23 = CFSTR("alert");
      -[DLWAnyTLSSession closeWithReason:](self, "closeWithReason:", v23);
    }
    else
    {
      if ( cmd != 6 )
        goto LABEL_26;
      v15 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession padding](self, "padding"));
      -[DLWAnyTLSPadding updateSchemeWithData:](v15, "updateSchemeWithData:", v11);
      objc_release(v15);
      if ( byte_100804E10 != 1 )
        goto LABEL_26;
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWMuxSessionDelegate log:format:](
        v16,
        "log:format:",
        3,
        CFSTR("anytls session <%@> update padding scheme => %.*s"),
        v17,
        -[NSMutableData length](v11, "length"),
        -[NSMutableData bytes](objc_retainAutorelease(v11), "bytes"));
      objc_release(v17);
    }
    v24 = v16;
LABEL_25:
    objc_release(v24);
    goto LABEL_26;
  }
  objc_release(v8);
  if ( !v9 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", self->chunkLength));
    -[DLWAnyTLSSession setMessage:](self, "setMessage:", v12);
    objc_release(v12);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession message](self, "message"));
  -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", a3, a4);
  objc_release(v13);
}