// -[DLWSSBackend backendWriteData:] @ 0x1001bce04 size=0x288
id __cdecl -[DLWSSBackend backendWriteData:](DLWSSBackend *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  DLWBackendAddress *v6; // x23
  wa_address_s *v7; // x22
  wa_shadowsocks_crypto_s *v8; // x21
  void *v9; // x1
  wa_shadowsocks_crypto_s *encryptor; // x0
  unsigned __int64 v11; // x21
  unsigned __int8 v12; // w0
  __int64 v13; // x8
  __int64 v14; // x8
  __int64 v15; // x1
  DLWServer *v16; // x21
  wa_shadowsocks_crypto_s *v17; // x8
  int v18; // w24
  wa_shadowsocks_crypto_s *v19; // x0
  DLWWSBackend *v20; // x20
  NSData *v21; // x20
  __int128 v23; // [xsp+0h] [xbp-60h] BYREF
  __int128 v24; // [xsp+10h] [xbp-50h]
  __int64 v25; // [xsp+20h] [xbp-40h]

  v4 = objc_retain(a3);
  v25 = 0;
  v24 = 0u;
  if ( -[DLWBackend isDatagram](self, "isDatagram", 0, 0) )
  {
    v5 = (char *)objc_msgSend(v4, "length");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v7 = -[DLWBackendAddress address](v6, "address");
    objc_release(v6);
    if ( -[DLWUoTBackend isUoTVersion2](self, "isUoTVersion2") )
    {
      if ( !-[DLWUoTBackend isUoTRequest](self, "isUoTRequest") )
        v5 += v7->var6 + 1;
    }
    else
    {
      v5 += v7->var6;
    }
    encryptor = self->encryptor;
    v9 = v5;
  }
  else
  {
    v8 = self->encryptor;
    v9 = objc_msgSend(v4, "length");
    encryptor = v8;
  }
  v11 = sub_10017B5C0(encryptor, v9);
  if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
  {
    v15 = sub_10014E144(self->tls, v11);
  }
  else
  {
    v12 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    v13 = 8;
    if ( v11 < 0x7E )
      v13 = 6;
    v14 = v13 + v11;
    if ( (v12 & 0x20) != 0 )
      v15 = v14;
    else
      v15 = v11;
  }
  sub_1000C14E4(&v23, v15);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    -[DLWUoTBackend forwardBuffer:payload:](self, "forwardBuffer:payload:", &v23, v4);
  else
    sub_1000C15A0(&v23, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer ota](v16, "ota") && (v17 = self->encryptor) != 0 )
  {
    v18 = dword_10055F6C0[v17->var2->var9];
    objc_release(v16);
    if ( !v18 )
      sub_10017BB74(self->encryptor, &v23, &self->counter);
  }
  else
  {
    objc_release(v16);
  }
  v19 = self->encryptor;
  if ( v19 )
    sub_10017B63C((int)v19, (int)&v23);
  if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
  {
    sub_10014E168((int)self->tls, (int)&v23, 0);
  }
  else if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
    -[DLWWSBackend websocketBinaryFrame:](v20, "websocketBinaryFrame:", &v23);
    objc_release(v20);
  }
  v21 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v25,
            (_QWORD)v24,
            1));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v21);
}