// -[DLWBrookBackend backendWriteData:] @ 0x1001ab7e0 size=0xd4
id __cdecl -[DLWBrookBackend backendWriteData:](DLWBrookBackend *self, SEL a2, id a3)
{
  wa_shadowsocks3_crypto_s *encryptor; // x20
  id v5; // x21
  __int64 v6; // x0
  void *v7; // x20
  void *v8; // x22
  __int128 v10; // [xsp+0h] [xbp-60h] BYREF
  __int128 v11; // [xsp+10h] [xbp-50h]
  __int64 v12; // [xsp+20h] [xbp-40h]

  v12 = 0;
  v10 = 0u;
  v11 = 0u;
  encryptor = self->encryptor;
  v5 = objc_retain(a3);
  v6 = sub_10010FF98(encryptor, objc_msgSend(v5, "length", 0, 0));
  sub_1000C14E4(&v10, v6);
  v7 = objc_msgSend(objc_retainAutorelease(v5), "bytes");
  v8 = objc_msgSend(v5, "length");
  objc_release(v5);
  sub_1000C174C(&v10, v7, v8);
  sub_100110228(self->encryptor, &v10);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v12,
               (_QWORD)v11,
               1)));
}