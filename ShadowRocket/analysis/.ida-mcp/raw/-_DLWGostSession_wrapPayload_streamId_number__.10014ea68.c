// -[DLWGostSession wrapPayload:streamId:number:] @ 0x10014ea68 size=0x17c
id __cdecl -[DLWGostSession wrapPayload:streamId:number:](
        DLWGostSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5)
{
  id v7; // x20
  unsigned __int16 v8; // w0
  __int64 v9; // x8
  __int64 v10; // x23
  wa_shadowsocks_crypto_s *encryptor; // x8
  __int64 v12; // x1
  void *v13; // x21
  wa_shadowsocks_crypto_s *v14; // x0
  __int128 v16; // [xsp+0h] [xbp-60h] BYREF
  __int128 v17; // [xsp+10h] [xbp-50h]
  __int64 v18; // [xsp+20h] [xbp-40h]
  unsigned __int16 v19; // [xsp+2Ah] [xbp-36h] BYREF
  unsigned int v20; // [xsp+2Ch] [xbp-34h] BYREF

  v20 = a4;
  v7 = objc_retain(a3);
  v8 = (unsigned __int16)objc_msgSend(v7, "length");
  v19 = v8;
  v9 = 8;
  if ( !a5 )
    v9 = 16;
  v10 = v9 + v8;
  encryptor = self->encryptor;
  if ( encryptor )
    v10 += 2 * sub_1000EACE0(encryptor->var2->var9) + 2;
  if ( -[DLWGostSession usingWS](self, "usingWS") )
    v12 = v10 + 8;
  else
    v12 = v10;
  v18 = 0;
  v16 = 0u;
  v17 = 0u;
  sub_1000C14E4(&v16, v12);
  if ( !a5 )
  {
    sub_1000C15A0(&v16, &unk_10055FA8A, 4);
    sub_1000C15A0(&v16, &v20, 4);
  }
  sub_1000C15A0(&v16, "\x01\x02", 2);
  sub_1000C15A0(&v16, &v19, 2);
  sub_1000C15A0(&v16, &v20, 4);
  v13 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
  objc_release(v7);
  sub_1000C15A0(&v16, v13, v19);
  v14 = self->encryptor;
  if ( v14 )
    sub_10017B63C((int)v14, (int)&v16);
  if ( -[DLWGostSession usingWS](self, "usingWS") )
    -[DLWGostSession websocketFrameWithBytes:](self, "websocketFrameWithBytes:", &v16);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v18,
               (_QWORD)v17,
               1)));
}