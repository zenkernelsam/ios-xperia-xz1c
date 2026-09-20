// -[DLWTUICBackend backendHandshake] @ 0x1000c2840 size=0x144
bool __cdecl -[DLWTUICBackend backendHandshake](DLWTUICBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x20
  wa_address_s *v4; // x21
  DLWBackendAddress *v5; // x20
  NSData *v6; // x20
  DLWBackendDelegate *v7; // x19
  __int128 v9; // [xsp+0h] [xbp-50h] BYREF
  __int128 v10; // [xsp+10h] [xbp-40h]
  __int64 v11; // [xsp+20h] [xbp-30h]

  if ( !-[DLWBackend isDatagram](self, "isDatagram") && !-[DLWTUICBackend handshaked](self, "handshaked") )
  {
    -[DLWTUICBackend setHandshaked:](self, "setHandshaked:", 1);
    v11 = 0;
    v10 = 0u;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint", 0, 0));
    v4 = -[DLWBackendAddress address](v3, "address");
    objc_release(v3);
    sub_1000C14E4(&v9, v4->var6 + 2LL);
    if ( self->version )
      sub_1000C15A0(&v9, &self->version, 1);
    sub_1000C15A0(&v9, "\x01", 1);
    -[DLWTUICBackend appendAddressToBuffer:](self, "appendAddressToBuffer:", &v9);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    -[DLWBackendAddress cleanup](v5, "cleanup");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v11,
             (_QWORD)v10,
             1));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v7, "writeProxyWithData:startWriting:", v6, 1);
    objc_release(v7);
    objc_release(v6);
  }
  return 1;
}