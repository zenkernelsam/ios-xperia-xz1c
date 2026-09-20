// -[DLWTcpStream writeLocalWithData:] @ 0x1001854e0
void __cdecl -[DLWTcpStream writeLocalWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  OpenSSLContext *mitmSSLRef; // x23
  id v6; // x0
  id v7; // x22
  void *v8; // x20
  void *v9; // x21

  mitmSSLRef = self->mitmSSLRef;
  v6 = objc_retainAutorelease(a3);
  v7 = objc_retain(a3);
  v8 = objc_msgSend(v7, "bytes");
  v9 = objc_msgSend(v7, "length");
  objc_release(v7);
  if ( mitmSSLRef )
    -[DLWTcpStream mitmSendToClientWithBytes:length:](self, "mitmSendToClientWithBytes:length:", v8, v9);
  else
    -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", v8, v9);
}
