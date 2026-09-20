// -[DLWAnyTLSBackend backendHandshake] @ 0x1001a3c60 size=0x23c
bool __cdecl -[DLWAnyTLSBackend backendHandshake](DLWAnyTLSBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x20
  wa_address_s *v4; // x0
  __int64 v5; // x8
  DLWBackendAddress *v6; // x20
  NSData *v7; // x20
  DLWBackendDelegate *v8; // x21
  id v9; // x22
  void *v10; // x21
  NSMutableData *v11; // x22
  id v12; // x23
  void *v13; // x21
  DLWBackendDelegate *v14; // x19
  __int128 v16; // [xsp+0h] [xbp-80h] BYREF
  __int128 v17; // [xsp+10h] [xbp-70h]
  __int64 v18; // [xsp+20h] [xbp-60h]
  $A5A50BFE5FA4AAD6FA38939656133387 var0; // [xsp+30h] [xbp-50h] BYREF
  __int64 v20; // [xsp+40h] [xbp-40h]

  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    var0 = 0u;
    v20 = 0;
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      sub_1000C1BA8(&var0, "sp.v2.udp-over-tcp.arpa", 0);
    }
    else
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      v4 = -[DLWBackendAddress address](v3, "address");
      v5 = *(_QWORD *)&v4->var1;
      var0 = v4->var0;
      v20 = v5;
      objc_release(v3);
    }
    v18 = 0;
    v16 = 0u;
    v17 = 0u;
    sub_1000C14E4(&v16, HIWORD(v20));
    sub_1000C1C14(&v16, &var0);
    if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      -[DLWBackendAddress cleanup](v6, "cleanup");
      objc_release(v6);
    }
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v18,
             (_QWORD)v17,
             1));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v7, 1);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v10 = objc_msgSend(v9, "pendingProxyDataLengthForWrite");
    objc_release(v9);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v10));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
      v13 = objc_msgSend(
              v12,
              "takeProxyDataWithBytes:length:",
              -[NSMutableData mutableBytes](objc_retainAutorelease(v11), "mutableBytes"),
              v10);
      objc_release(v12);
      -[NSMutableData setLength:](v11, "setLength:", v13);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
      -[DLWBackendDelegate writeProxyWithData:startWriting:](v14, "writeProxyWithData:startWriting:", v11, 1);
      objc_release(v14);
      objc_release(v11);
    }
    objc_release(v7);
  }
  return 1;
}