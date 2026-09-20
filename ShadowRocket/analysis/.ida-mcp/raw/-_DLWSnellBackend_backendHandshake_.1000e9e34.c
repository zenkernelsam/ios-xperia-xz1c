// -[DLWSnellBackend backendHandshake] @ 0x1000e9e34 size=0xb0
bool __cdecl -[DLWSnellBackend backendHandshake](DLWSnellBackend *self, SEL a2)
{
  NSData *v3; // x20
  DLWBackendDelegate *v4; // x19
  __int128 v6; // [xsp+0h] [xbp-40h] BYREF
  __int128 v7; // [xsp+10h] [xbp-30h]
  __int64 v8; // [xsp+20h] [xbp-20h]

  if ( (-[DLWBackend flags](self, "flags") & 0x10) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10);
    v8 = 0;
    v6 = 0u;
    v7 = 0u;
    -[DLWSnellBackend handshakeBuffer:](self, "handshakeBuffer:", &v6);
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v8,
             (_QWORD)v7,
             1));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v4, "writeProxyWithData:startWriting:", v3, 1);
    objc_release(v4);
    objc_release(v3);
  }
  return 1;
}