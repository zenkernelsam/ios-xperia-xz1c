// -[DLWTcpStream sendUnavailableMessage] @ 0x100181544
void __cdecl -[DLWTcpStream sendUnavailableMessage](DLWTcpStream *self, SEL a2)
{
  NSString *v3; // x20

  if ( (-[DLWBaseStream flags](self, "flags") & 0x80000) != 0 )
  {
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n")));
    -[DLWTcpStream closeAfterResponse:](self, "closeAfterResponse:", v3);
    objc_release(v3);
  }
}
