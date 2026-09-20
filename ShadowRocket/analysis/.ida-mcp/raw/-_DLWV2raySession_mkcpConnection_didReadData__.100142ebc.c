// -[DLWV2raySession mkcpConnection:didReadData:] @ 0x100142ebc size=0xe8
void __cdecl -[DLWV2raySession mkcpConnection:didReadData:](DLWV2raySession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x21
  NSMutableData *v7; // x21

  v5 = objc_retain(a4);
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  objc_release(v6);
  if ( v6 )
  {
    if ( -[DLWV2raySession tls](self, "tls") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession kcpSSLData](self, "kcpSSLData"));
      -[NSMutableData appendData:](v7, "appendData:", v5);
      objc_release(v7);
      if ( -[DLWMuxSession handshaked](self, "handshaked") )
        -[DLWV2raySession kcpSSLRead](self, "kcpSSLRead");
      else
        -[DLWV2raySession kcpSSLHandshake](self, "kcpSSLHandshake");
    }
    else
    {
      -[DLWV2raySession backendReadData:](self, "backendReadData:", v5);
    }
  }
  else
  {
    -[DLWV2raySession parseMuxBuffer:length:](
      self,
      "parseMuxBuffer:length:",
      objc_msgSend(objc_retainAutorelease(v5), "bytes"),
      objc_msgSend(v5, "length"));
  }
  objc_release(v5);
}