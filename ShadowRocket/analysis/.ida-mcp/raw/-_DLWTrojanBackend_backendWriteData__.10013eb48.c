// -[DLWTrojanBackend backendWriteData:] @ 0x10013eb48 size=0x2ec
id __cdecl -[DLWTrojanBackend backendWriteData:](DLWTrojanBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackendAddress *v5; // x21
  wa_address_s *v6; // x22
  __int64 var6; // x21
  char *v8; // x21
  unsigned __int64 v9; // x21
  unsigned __int8 v10; // w0
  __int64 v11; // x8
  DLWServer *v12; // x21
  unsigned __int8 v13; // w22
  wa_shadowsocks_crypto_s *encryptor; // x0
  DLWServer *v15; // x21
  unsigned int v16; // w22
  NSData *v17; // x0
  DLWWSBackend *v18; // x21
  NSData *v19; // x20
  __int64 v20; // x21
  char *v21; // x21
  unsigned __int8 v22; // w0
  __int64 v23; // x8
  DLWWSBackend *v24; // x20
  __int16 v26; // [xsp+Eh] [xbp-62h] BYREF
  __int128 v27; // [xsp+10h] [xbp-60h] BYREF
  __int128 v28; // [xsp+20h] [xbp-50h]
  __int64 v29; // [xsp+30h] [xbp-40h]

  v4 = objc_retain(a3);
  v29 = 0;
  v27 = 0u;
  v28 = 0u;
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v6 = -[DLWBackendAddress address](v5, "address");
    objc_release(v5);
    var6 = v6->var6;
    v8 = (char *)objc_msgSend(v4, "length") + var6;
    if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 4) != 0 )
      v9 = (unsigned __int64)(v8 + 22);
    else
      v9 = (unsigned __int64)(v8 + 4);
    v10 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    v11 = 8;
    if ( v9 < 0x7E )
      v11 = 6;
    if ( (v10 & 2) == 0 )
      v11 = 0;
    sub_1000C14E4(&v27, v11 + v9);
    sub_1000C1C14(&v27, v6);
    v26 = bswap32((unsigned int)objc_msgSend(v4, "length")) >> 16;
    sub_1000C15A0(&v27, &v26, 2);
    sub_1000C15A0(&v27, "\r\n", 2);
    sub_1000C15A0(&v27, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = -[DLWServer mux](v12, "mux");
    objc_release(v12);
    if ( (v13 & 1) != 0 )
      goto LABEL_25;
    if ( (-[DLWBackend flags](self, "flags") & 4) == 0 )
    {
LABEL_23:
      if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
      {
        v24 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
        -[DLWWSBackend websocketBinaryFrame:](v24, "websocketBinaryFrame:", &v27);
        objc_release(v24);
      }
LABEL_25:
      v17 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v29,
                (_QWORD)v28,
                1));
      goto LABEL_26;
    }
    encryptor = self->encryptor;
LABEL_22:
    sub_10017B63C((int)encryptor, (int)&v27);
    goto LABEL_23;
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v16 = -[DLWServer mux](v15, "mux");
  objc_release(v15);
  if ( v16 )
    goto LABEL_13;
  if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
  {
    v20 = sub_1000EACE0(self->encryptor->var2->var9);
    v21 = (char *)objc_msgSend(v4, "length") + 2 * v20 + 2;
    v22 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    v23 = 8;
    if ( (unsigned __int64)v21 < 0x7E )
      v23 = 6;
    if ( (v22 & 2) == 0 )
      v23 = 0;
    sub_1000C14E4(&v27, &v21[v23]);
    sub_1000C15A0(&v27, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
    encryptor = self->encryptor;
    goto LABEL_22;
  }
  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
LABEL_13:
    v17 = (NSData *)objc_retain(v4);
LABEL_26:
    v19 = v17;
    goto LABEL_27;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
  v19 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWWSBackend backendWriteData:](v18, "backendWriteData:", v4));
  objc_release(v18);
LABEL_27:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v19);
}