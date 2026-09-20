// -[DLWTcpStream mitmSession:didSendDataToClient:] @ 0x100185928 size=0x64
void __cdecl -[DLWTcpStream mitmSession:didSendDataToClient:](DLWTcpStream *self, SEL a2, id a3, id a4)
{
  id v6; // x0
  id v7; // x19
  void *v8; // x21
  void *v9; // x22

  v6 = objc_retainAutorelease(a4);
  v7 = objc_retain(a4);
  v8 = objc_msgSend(v7, "bytes");
  v9 = objc_msgSend(v7, "length");
  objc_release(v7);
  -[DLWTcpStream mitmSendToClientWithBytes:length:](self, "mitmSendToClientWithBytes:length:", v8, v9);
}