// -[DLWSnellBackend handshakeBuffer:] @ 0x1000e9a58 size=0x2fc
void __cdecl -[DLWSnellBackend handshakeBuffer:](DLWSnellBackend *self, SEL a2, wa_buf_s *a3)
{
  void *v5; // x21
  id v6; // x22
  NSString *v7; // x22
  unsigned __int8 v8; // w0
  NSString *v9; // x22
  const char *v10; // x23
  id v11; // x22
  unsigned int version; // w8
  unsigned __int8 v13; // w21
  unsigned __int8 v14; // w0
  wa_obfs_s *tls; // x0
  int v16; // w1
  char *v17; // x2
  DLWServer *v18; // x21
  id v19; // x22
  char *v20; // x23
  unsigned __int8 v21; // [xsp+Bh] [xbp-35h] BYREF
  __int16 v22; // [xsp+Ch] [xbp-34h] BYREF
  unsigned __int8 v23; // [xsp+Fh] [xbp-31h] BYREF

  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v5 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v5 = objc_msgSend(v6, "pendingProxyDataLengthForWrite");
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  sub_1000C14E4(a3, (char *)-[NSString length](v7, "length") + (_QWORD)v5 + 70);
  objc_release(v7);
  sub_1000C15A0(a3, "\x01", 1);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    v8 = 6;
  else
    v8 = -[DLWSnellBackend connectCommand](self, "connectCommand");
  v23 = v8;
  sub_1000C15A0(a3, &v23, 1);
  sub_1000C15A0(a3, &unk_10055F51D, 1);
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v22 = __rev16(-[DLWBackend port](self, "port"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
    objc_release(v9);
    v21 = strlen(v10);
    sub_1000C15A0(a3, &v21, 1);
    sub_1000C15A0(a3, v10, v21);
    sub_1000C15A0(a3, &v22, 2);
  }
  if ( v5 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    a3->var2 += (unsigned __int64)objc_msgSend(v11, "takeProxyDataWithBytes:length:", &a3->var4[a3->var2], v5);
    objc_release(v11);
  }
  if ( !-[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto") )
  {
    version = self->version;
    if ( version == 6 )
    {
      if ( !(unsigned int)sub_1001590C0(self->encryptor.legacy, a3, -[DLWBackend isDatagram](self, "isDatagram")) )
        goto LABEL_17;
    }
    else if ( version < 4 )
    {
      sub_100110228(self->encryptor.legacy, a3);
    }
    else if ( !(unsigned int)sub_100157D10(self->encryptor.legacy, a3, -[DLWBackend isDatagram](self, "isDatagram")) )
    {
LABEL_17:
      sub_1000C153C(a3);
      return;
    }
    v13 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    v14 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    if ( (v13 & 4) != 0 )
    {
      if ( (v14 & 2) == 0 )
      {
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
        -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", a3);
      }
    }
    else if ( (v14 & 8) != 0 )
    {
      tls = self->tls;
      if ( tls->var0 )
      {
        v16 = (int)a3;
        v17 = 0;
      }
      else
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v18, "randomHost"));
        v20 = (char *)objc_msgSend(objc_retainAutorelease(v19), "UTF8String");
        objc_release(v19);
        objc_release(v18);
        tls = self->tls;
        v16 = (int)a3;
        v17 = v20;
      }
      sub_10014E168((int)tls, v16, v17);
    }
  }
}