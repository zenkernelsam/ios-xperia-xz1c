// -[DLWVmessBackend transformBytes:length:operation:appendToData:appendToBuffer:] @ 0x1000cef54 size=0x48c
bool __cdecl -[DLWVmessBackend transformBytes:length:operation:appendToData:appendToBuffer:](
        DLWVmessBackend *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        int a5,
        id *a6,
        wa_buf_s *a7)
{
  DLWLogger *v10; // x20
  const char *v11; // x24
  DLWServer *v12; // x21
  NSString *v13; // x22
  DLWServer *v14; // x0
  bool v15; // w20
  const char *v16; // x24
  DLWServer *v17; // x22
  NSString *v18; // x23
  NSString *v19; // x0
  __int64 v23; // x0
  __int64 v24; // x24
  const char *v25; // x25
  const char *v26; // x26
  NSString *v27; // x25
  unsigned __int8 v28; // w21
  __int64 v29; // [xsp+18h] [xbp-B8h]
  id v30; // [xsp+28h] [xbp-A8h] BYREF
  _OWORD v31[3]; // [xsp+30h] [xbp-A0h] BYREF
  _OWORD v32[3]; // [xsp+60h] [xbp-70h] BYREF

  if ( a4 )
  {
    if ( !self->vless_stream )
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_18;
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v16 = "vless";
      else
        v16 = "vmess";
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        3,
        CFSTR("backend %s <%@> vless stream missing for %s"),
        v16,
        v18,
        off_10071AF30[a5],
        v29);
      goto LABEL_15;
    }
    if ( a4 >> 31 )
    {
      if ( byte_100804E10 == 1 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
        if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
          v11 = "vless";
        else
          v11 = "vmess";
        v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
        -[DLWLogger log:format:](
          v10,
          "log:format:",
          3,
          CFSTR("backend %s <%@> vless stream data too large => %zu"),
          v11,
          v13,
          a4);
        objc_release(v13);
        v14 = v12;
        goto LABEL_17;
      }
LABEL_18:
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
      return 0;
    }
    memset(v32, 0, sizeof(v32));
    memset(v31, 0, sizeof(v31));
    if ( a5 == 2 )
    {
      v23 = VLESS_STREAM_write_handshake_ex();
    }
    else if ( a5 == 1 )
    {
      v23 = VLESS_STREAM_write_ex();
    }
    else
    {
      if ( a5 )
      {
        v24 = 0;
        goto LABEL_34;
      }
      v23 = VLESS_STREAM_feed_network_ex();
    }
    v24 = v23;
    if ( (v23 & 0x80000000) != 0 )
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_18;
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v25 = "vless";
      else
        v25 = "vmess";
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        3,
        CFSTR("backend %s <%@> vless stream operation => %s error => %d"),
        v25,
        v18,
        off_10071AF30[a5],
        v24);
LABEL_15:
      v19 = v18;
      goto LABEL_16;
    }
LABEL_34:
    if ( (_DWORD)v24 == (_DWORD)a4 )
    {
      if ( a5 )
      {
        if ( -[DLWVmessBackend appendStreamBuffer:toData:toBuffer:](
               self,
               "appendStreamBuffer:toData:toBuffer:",
               v31,
               a6,
               a7) )
        {
          v15 = 1;
          -[DLWVmessBackend consumeStreamBuffer:kind:](self, "consumeStreamBuffer:kind:", v31, 1);
          VLESS_STREAM_reclaim_memory(self->vless_stream, 0);
          return v15;
        }
      }
      else
      {
        v30 = 0;
        if ( -[DLWVmessBackend appendStreamBuffer:toData:toBuffer:](
               self,
               "appendStreamBuffer:toData:toBuffer:",
               v32,
               a6,
               a7) )
        {
          if ( -[DLWVmessBackend appendStreamBuffer:toData:](self, "appendStreamBuffer:toData:", v31, &v30) )
          {
            -[DLWVmessBackend consumeStreamBuffer:kind:](self, "consumeStreamBuffer:kind:", v32, 0);
            -[DLWVmessBackend consumeStreamBuffer:kind:](self, "consumeStreamBuffer:kind:", v31, 1);
            VLESS_STREAM_reclaim_memory(self->vless_stream, 0);
            v28 = -[DLWVmessBackend writeCiphertext:](self, "writeCiphertext:", v30);
            objc_release(v30);
            if ( (v28 & 1) != 0 )
            {
              if ( (unsigned int)VLESS_STREAM_is_enc_finished(self->vless_stream) )
                -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000000);
              if ( -[DLWVmessBackend drainStreamOutput:toData:toBuffer:](
                     self,
                     "drainStreamOutput:toData:toBuffer:",
                     0,
                     a6,
                     a7) )
              {
                return -[DLWVmessBackend flushCiphertext](self, "flushCiphertext");
              }
            }
          }
          else
          {
            objc_release(v30);
          }
        }
      }
      return 0;
    }
    if ( byte_100804E10 != 1 )
      goto LABEL_18;
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v26 = "vless";
    else
      v26 = "vmess";
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("backend %s <%@> vless stream %s incomplete => %d/%d"),
      v26,
      v27,
      off_10071AF30[a5],
      v24,
      a4);
    v19 = v27;
LABEL_16:
    objc_release(v19);
    v14 = v17;
LABEL_17:
    objc_release(v14);
    objc_release(v10);
    goto LABEL_18;
  }
  return 1;
}