// -[DLWTcpStream closeAfterResponse:] @ 0x100183564
void __cdecl -[DLWTcpStream closeAfterResponse:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x22

  v4 = objc_retain(a3);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "UTF8String");
  v6 = objc_msgSend(v4, "length");
  objc_release(v4);
  -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", v5, v6);
}
