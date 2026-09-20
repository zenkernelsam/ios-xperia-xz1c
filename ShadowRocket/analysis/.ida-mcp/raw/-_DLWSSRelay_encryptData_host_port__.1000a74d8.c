// -[DLWSSRelay encryptData:host:port:] @ 0x1000a74d8
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWSSRelay encryptData:host:port:](DLWSSRelay *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  __int64 v5; // x21
  id v8; // x19
  id v9; // x22
  wa_shadowsocks_crypto_s *encryptor; // x8
  int v11; // w0
  int v12; // w23
  wa_address_s *v13; // x21
  void *v14; // x0
  __int64 v15; // x1
  __int64 v16; // x0
  wa_shadowsocks_crypto_s *v17; // x0
  __int64 v18; // x3
  NSData *v19; // x20
  int v21; // [xsp+Ch] [xbp-74h] BYREF
  __int128 v22; // [xsp+10h] [xbp-70h] BYREF
  __int128 v23; // [xsp+20h] [xbp-60h]
  __int64 v24; // [xsp+30h] [xbp-50h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWRelay setTotalSend:](self, "setTotalSend:", (char *)-[DLWRelay totalSend](self, "totalSend") + 1);
  v24 = 0;
  v22 = 0u;
  v23 = 0u;
  v21 = 0;
  encryptor = self->encryptor;
  if ( encryptor && encryptor->var2->var7 == 8 )
  {
    v11 = time(0);
    v12 = v11;
    v21 = v11;
    if ( (v11 & 1) == 0 )
    {
      v21 = v11 | 1;
      v12 = 1;
    }
  }
  else
  {
    v12 = 0;
  }
  -[DLWBackendAddress setPort:](self->endpoint, "setPort:", v5);
  -[DLWBackendAddress setHost:](self->endpoint, "setHost:", v9);
  objc_release(v9);
  v13 = -[DLWBackendAddress address](self->endpoint, "address");
  v14 = objc_msgSend(v8, "length");
  if ( v12 )
    v15 = (__int64)v14 + v13->var6 + 4;
  else
    v15 = (__int64)v14 + v13->var6;
  v16 = sub_10017B5C0(self->encryptor, v15);
  sub_1000C14E4(&v22, v16);
  if ( v12 )
    sub_1000C15A0(&v22, &v21, 4);
  sub_1000C1C14(&v22, v13);
  sub_1000C15A0(&v22, objc_msgSend(objc_retainAutorelease(v8), "bytes"), objc_msgSend(v8, "length"));
  v17 = self->encryptor;
  v18 = v23;
  if ( v17 && (_QWORD)v23 )
  {
    sub_10017B63C((int)v17, (int)&v22);
    v18 = v23;
  }
  v19 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v24,
            v18,
            1));
  objc_release(v8);
  return objc_autoreleaseReturnValue(v19);
}
