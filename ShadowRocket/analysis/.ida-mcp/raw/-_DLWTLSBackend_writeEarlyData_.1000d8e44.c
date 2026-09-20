// -[DLWTLSBackend writeEarlyData] @ 0x1000d8e44 size=0x98
void __cdecl -[DLWTLSBackend writeEarlyData](DLWTLSBackend *self, SEL a2)
{
  NSMutableData *v3; // x21
  id v4; // x20
  DLWBackendDelegate *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend earlyData](self, "earlyData"));
  -[DLWTLSBackend setEarlyData:](self, "setEarlyData:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend tlsWriteData:](self, "tlsWriteData:", v3));
  objc_release(v3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v5, "writeProxyWithData:startWriting:", v4, 1);
    objc_release(v5);
  }
  objc_release(v4);
}