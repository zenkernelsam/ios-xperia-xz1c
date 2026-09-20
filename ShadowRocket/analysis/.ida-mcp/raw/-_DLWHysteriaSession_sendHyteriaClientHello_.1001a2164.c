// -[DLWHysteriaSession sendHyteriaClientHello] @ 0x1001a2164 size=0x324
bool __cdecl -[DLWHysteriaSession sendHyteriaClientHello](DLWHysteriaSession *self, SEL a2)
{
  bool v3; // w20
  __int64 v4; // x0
  NSString *v5; // x21
  DLWServer *v6; // x22
  NSString *v7; // x23
  const char *v8; // x21
  unsigned int v9; // w23
  DLWServer *v10; // x24
  NSString *v11; // x25
  unsigned int v12; // w26
  unsigned __int64 v13; // x8
  DLWServer *v14; // x24
  NSString *v15; // x25
  unsigned int v16; // w26
  unsigned __int64 v17; // x8
  signed __int64 v18; // x21
  DLWLogger *v19; // x22
  NSString *v20; // x23
  unsigned int flags; // w9
  __int16 v23; // [xsp+1Eh] [xbp-A2h] BYREF
  unsigned __int64 v24; // [xsp+20h] [xbp-A0h] BYREF
  unsigned __int64 v25; // [xsp+28h] [xbp-98h] BYREF
  __int128 v26; // [xsp+30h] [xbp-90h] BYREF
  __int128 v27; // [xsp+40h] [xbp-80h]
  __int64 v28; // [xsp+50h] [xbp-70h]
  char v29; // [xsp+67h] [xbp-59h] BYREF
  __int64 v30; // [xsp+68h] [xbp-58h] BYREF

  if ( self->pendingDatagram )
  {
    self->flags |= 0x800000u;
    -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
    return 1;
  }
  else
  {
    v30 = -1;
    v4 = ngtcp2_conn_open_bidi_stream(self->conn, &v30, 0);
    v3 = (_DWORD)v4 == 0;
    if ( (_DWORD)v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("ngtcp2_conn_open_bidi_stream => %s"),
               ngtcp2_strerror(v4)));
      -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v5);
      objc_release(v5);
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v6, "password"));
      v8 = -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String");
      objc_release(v7);
      objc_release(v6);
      v9 = strlen(v8);
      v29 = 3;
      v28 = 0;
      v26 = 0u;
      v27 = 0u;
      sub_1000C14E4(&v26, (unsigned __int16)v9 + 19LL);
      sub_1000C15A0(&v26, &v29, 1);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer upmbps](v10, "upmbps"));
      v12 = -[NSString intValue](v11, "intValue");
      objc_release(v11);
      objc_release(v10);
      LODWORD(v13) = 125000 * v12;
      if ( v12 )
        v13 = (unsigned int)v13;
      else
        v13 = 12500000;
      v25 = bswap64(v13);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer downmbps](v14, "downmbps"));
      v16 = -[NSString intValue](v15, "intValue");
      objc_release(v15);
      objc_release(v14);
      LODWORD(v17) = 125000 * v16;
      if ( v16 )
        v17 = (unsigned int)v17;
      else
        v17 = 12500000;
      v24 = bswap64(v17);
      sub_1000C15A0(&v26, &v25, 8);
      sub_1000C15A0(&v26, &v24, 8);
      v23 = bswap32(v9) >> 16;
      sub_1000C15A0(&v26, &v23, 2);
      if ( (_WORD)v9 )
        sub_1000C15A0(&v26, v8, (unsigned __int16)v9);
      v18 = -[DLWHysteriaSession sendBytes:length:streamId:flags:](
              self,
              "sendBytes:length:streamId:flags:",
              v28,
              (_QWORD)v27,
              v30,
              2);
      sub_1000C153C(&v26);
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          3,
          CFSTR("hysteria session <%@> send client hello => %zd"),
          v20,
          v18);
        objc_release(v20);
        objc_release(v19);
      }
      flags = self->flags;
      if ( (flags & 0x200) != 0 )
      {
        self->flags = flags | 1;
        -[DLWMuxWindowSession notifyDidHandshake](self, "notifyDidHandshake");
      }
    }
  }
  return v3;
}