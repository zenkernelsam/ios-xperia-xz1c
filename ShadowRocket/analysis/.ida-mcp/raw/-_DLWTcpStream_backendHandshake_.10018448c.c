// -[DLWTcpStream backendHandshake] @ 0x10018448c
void __cdecl -[DLWTcpStream backendHandshake](DLWTcpStream *self, SEL a2)
{
  DLWBackend *v3; // x20
  unsigned int v4; // w21
  DLWBackend *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v4 = (unsigned int)-[DLWBackend backendHandshake](v3, "backendHandshake");
  objc_release(v3);
  if ( v4 )
  {
    -[DLWTcpStream sendPendingData](self, "sendPendingData");
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend success](v5, "success");
    objc_release(v5);
  }
}
