// -[DLWTrojanBackend generateAuthData] @ 0x10013f2f0 size=0x2a0
id __cdecl -[DLWTrojanBackend generateAuthData](DLWTrojanBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x21
  wa_address_s *v4; // x20
  DLWServer *v5; // x21
  unsigned __int64 v6; // x23
  void *v7; // x21
  id v8; // x22
  unsigned __int8 v9; // w0
  __int64 v10; // x8
  DLWServer *v11; // x22
  wa_crypto_settings_s *v12; // x23
  DLWServer *v13; // x24
  char *v14; // x1
  id v15; // x20
  char *v16; // x0
  DLWWSBackend *v17; // x19
  __int128 v19; // [xsp+0h] [xbp-70h] BYREF
  __int128 v20; // [xsp+10h] [xbp-60h]
  __int64 v21; // [xsp+20h] [xbp-50h]

  v21 = 0;
  v20 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint", 0, 0));
  v4 = -[DLWBackendAddress address](v3, "address");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = *((_QWORD *)-[DLWServer settings](v5, "settings") + 3) + v4->var6 + 5LL;
  objc_release(v5);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v7 = 0;
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v7 = objc_msgSend(v8, "pendingProxyDataLengthForWrite");
    objc_release(v8);
    v6 += (unsigned __int64)v7;
  }
  if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
    v6 += 2 * sub_1000EACE0(self->encryptor->var2->var9) + self->encryptor->var2->var3 + 2;
  v9 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v10 = 8;
  if ( v6 < 0x7E )
    v10 = 6;
  if ( (v9 & 2) == 0 )
    v10 = 0;
  sub_1000C14E4(&v19, v10 + v6);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v12 = -[DLWServer settings](v11, "settings");
  v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  sub_1000C15A0(&v19, v12->var4, *((_QWORD *)-[DLWServer settings](v13, "settings") + 3));
  objc_release(v13);
  objc_release(v11);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v14 = "\r\n\x03";
  }
  else if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
  {
    v14 = "\r\n\xF0\x01";
  }
  else
  {
    v14 = "\r\n\x01";
  }
  sub_1000C15A0(&v19, v14, 3);
  sub_1000C1C14(&v19, v4);
  sub_1000C15A0(&v19, "\r\n", 2);
  if ( v7 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v16 = (char *)objc_msgSend(v15, "takeProxyDataWithBytes:length:", v21 + (_QWORD)v20, v7);
    *(_QWORD *)&v20 = &v16[v20];
    objc_release(v15);
  }
  if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
    sub_10017B63C((int)self->encryptor, (int)&v19);
  if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
    -[DLWWSBackend websocketBinaryFrame:](v17, "websocketBinaryFrame:", &v19);
    objc_release(v17);
  }
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v21,
               (_QWORD)v20,
               1)));
}