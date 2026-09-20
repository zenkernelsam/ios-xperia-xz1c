// -[DLWTcpStream sendContinueMessage] @ 0x1001814c0
void __cdecl -[DLWTcpStream sendContinueMessage](DLWTcpStream *self, SEL a2)
{
  if ( (-[DLWBaseStream flags](self, "flags") & 0x80000) != 0 )
  {
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
    -[DLWTcpStream sendToClientWithBytes:length:](
      self,
      "sendToClientWithBytes:length:",
      objc_msgSend(CFSTR("HTTP/1.1 200 Connection established\r\n\r\n"), "UTF8String"),
      objc_msgSend(CFSTR("HTTP/1.1 200 Connection established\r\n\r\n"), "length"));
  }
}
