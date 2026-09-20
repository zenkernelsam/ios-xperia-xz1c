// -[DLWMieruBackend backendHandshake] @ 0x1000c3ae4 size=0x170
bool __cdecl -[DLWMieruBackend backendHandshake](DLWMieruBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x20
  wa_address_s *v4; // x21
  char v5; // w8
  DLWBackendAddress *v6; // x20
  NSData *v7; // x20
  DLWBackendDelegate *v8; // x19
  char v10; // [xsp+Dh] [xbp-53h] BYREF
  char v11; // [xsp+Eh] [xbp-52h] BYREF
  char v12; // [xsp+Fh] [xbp-51h] BYREF
  __int128 v13; // [xsp+10h] [xbp-50h] BYREF
  __int128 v14; // [xsp+20h] [xbp-40h]
  __int64 v15; // [xsp+30h] [xbp-30h]

  if ( -[DLWMieruBackend requestSent](self, "requestSent") )
    return -[DLWMieruBackend responseReceived](self, "responseReceived");
  -[DLWMieruBackend setRequestSent:](self, "setRequestSent:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v4 = -[DLWBackendAddress address](v3, "address");
  objc_release(v3);
  v15 = 0;
  v13 = 0u;
  v14 = 0u;
  sub_1000C14E4(&v13, v4->var6 + 3LL);
  v12 = 5;
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    v5 = 3;
  else
    v5 = 1;
  v11 = v5;
  v10 = 0;
  sub_1000C15A0(&v13, &v12, 1);
  sub_1000C15A0(&v13, &v11, 1);
  sub_1000C15A0(&v13, &v10, 1);
  sub_1000C1C14(&v13, v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  -[DLWBackendAddress cleanup](v6, "cleanup");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v15,
           (_QWORD)v14,
           1));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v7, 1);
  objc_release(v8);
  objc_release(v7);
  return 0;
}