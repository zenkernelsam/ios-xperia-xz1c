// -[DLWSocksBackend socksConnect] @ 0x10018de9c size=0x70
void __cdecl -[DLWSocksBackend socksConnect](DLWSocksBackend *self, SEL a2)
{
  id v3; // x20
  DLWBackendDelegate *v4; // x19

  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWSocksBackend socksPacketWithData:](self, "socksPacketWithData:", 0));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v4, "writeProxyWithData:startWriting:", v3, 0);
  objc_release(v4);
  objc_release(v3);
}