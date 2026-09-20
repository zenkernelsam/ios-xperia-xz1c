// -[DLWVmessBackend backendWriteRequest] @ 0x1000d072c size=0x524
bool __cdecl -[DLWVmessBackend backendWriteRequest](DLWVmessBackend *self, SEL a2)
{
  __int64 v3; // x20
  DLWBackendAddress *v4; // x20
  wa_address_s *v5; // x21
  DLWBackendAddress *v6; // x20
  DLWLogger *v7; // x20
  const char *v8; // x25
  DLWServer *v9; // x21
  NSString *v10; // x22
  const char *v11; // x8
  bool v12; // w20
  NSData *v13; // x21
  DLWBackendDelegate *v14; // x19
  id v15; // x22
  char *v16; // x21
  id v17; // x20
  char *v18; // x0
  unsigned int v19; // w25
  wa_address_s *v20; // x20
  DLWServer *v21; // x21
  wa_crypto_settings_s *v22; // x20
  void *v23; // x21
  DLWServer *v24; // x22
  _BOOL8 v25; // x22
  DLWBackendAddress *v26; // x24
  wa_address_s *v27; // x23
  DLWBackendAddress *v28; // x21
  DLWBackendAddress *v29; // x20
  unsigned __int8 v30; // w20
  unsigned __int8 v31; // w0
  __int128 v33; // [xsp+20h] [xbp-90h] BYREF
  __int128 v34; // [xsp+30h] [xbp-80h]
  __int64 v35; // [xsp+40h] [xbp-70h]
  _QWORD v36[3]; // [xsp+50h] [xbp-60h] BYREF

  if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0
    || (-[DLWBackend flags](self, "flags") & 0x800000) != 0
    && !(unsigned int)VLESS_STREAM_is_enc_finished(self->vless_stream)
    && !-[DLWVmessBackend vlessStreamHandshake](self, "vlessStreamHandshake") )
  {
    return 0;
  }
  v35 = 0;
  v33 = 0u;
  v34 = 0u;
  if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v5 = -[DLWBackendAddress address](v4, "address");
    objc_release(v4);
    sub_1000C14E4(&v33, v5->var6);
    sub_1001D28B4(&v33, v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    -[DLWBackendAddress cleanup](v6, "cleanup");
LABEL_12:
    objc_release(v6);
    goto LABEL_13;
  }
  if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x10) != 0 )
    v3 = 512;
  else
    v3 = 256;
  if ( (-[DLWBackend flags](self, "flags") & 0x42030) != 0 )
  {
    sub_1000C14E4(&v33, v3);
  }
  else
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v16 = (char *)objc_msgSend(v15, "pendingProxyDataLengthForWrite");
    objc_release(v15);
    sub_1000C14E4(&v33, &v16[v3]);
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
      v18 = (char *)objc_msgSend(v17, "takeProxyDataWithBytes:length:", v35, v16);
      *(_QWORD *)&v34 = &v18[v34];
      objc_release(v17);
    }
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x800) != 0 )
    LOBYTE(v19) = 1;
  else
    v19 = (-[DLWBackend flags](self, "flags") >> 20) & 1;
  if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v22 = -[DLWServer settings](v21, "settings");
    objc_release(v21);
    if ( (-[DLWBackend flags](self, "flags") & 0x2000) != 0 )
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v23 = (void *)-[DLWServer xtls](v24, "xtls");
      objc_release(v24);
    }
    else
    {
      v23 = 0;
    }
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      v25 = ((-[DLWBackend flags](self, "flags") >> 20) & 1) == 0;
      if ( (v19 & 1) == 0 )
      {
LABEL_38:
        v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
        v27 = -[DLWBackendAddress address](v26, "address");
        objc_release(v26);
        goto LABEL_41;
      }
    }
    else
    {
      v25 = 0;
      if ( (v19 & 1) == 0 )
        goto LABEL_38;
    }
    v27 = 0;
LABEL_41:
    sub_1001D3B20(&v33, v22->var4, v27, v25, v23);
    if ( (v19 & 1) != 0 )
      goto LABEL_47;
    goto LABEL_45;
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x80000) != 0 )
  {
    v20 = 0;
    memset(v36, 0, sizeof(v36));
    if ( (v19 & 1) == 0 )
    {
      v20 = (wa_address_s *)v36;
      sub_1000C1BA8(v36, "sp.packet-addr.v2fly.arpa", 0);
    }
  }
  else if ( (v19 & 1) != 0 )
  {
    v20 = 0;
  }
  else
  {
    v28 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v20 = -[DLWBackendAddress address](v28, "address");
    objc_release(v28);
  }
  sub_1001D2A88(self->encryptor, &v33, v20);
  if ( (v19 & 1) == 0 )
  {
LABEL_45:
    if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    {
      v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      -[DLWBackendAddress cleanup](v29, "cleanup");
      objc_release(v29);
    }
  }
LABEL_47:
  if ( (-[DLWBackend flags](self, "flags") & 0x800000) != 0 )
  {
    -[DLWVmessBackend vlessStreamTransformBuffer:operation:](self, "vlessStreamTransformBuffer:operation:", &v33, 2);
    if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
    {
      sub_1000C153C(&v33);
      return 0;
    }
  }
  v30 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v31 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v30 & 0x10) != 0 )
  {
    if ( (v31 & 8) == 0 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
      -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", &v33);
    }
    goto LABEL_13;
  }
  if ( (v31 & 0x20) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
    -[DLWBackendAddress websocketBinaryFrame:](v6, "websocketBinaryFrame:", &v33);
    goto LABEL_12;
  }
LABEL_13:
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v8 = "vless";
    else
      v8 = "vmess";
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v9, "uuid"));
    if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v11 = "vless";
    else
      v11 = "vmess";
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("backend %s <%@> write %s header"), v8, v10, v11);
    objc_release(v10);
    objc_release(v9);
    objc_release(v7);
  }
  v12 = 1;
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v35,
            (_QWORD)v34,
            1));
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v14, "writeProxyWithData:startWriting:", v13, 1);
  objc_release(v14);
  objc_release(v13);
  return v12;
}