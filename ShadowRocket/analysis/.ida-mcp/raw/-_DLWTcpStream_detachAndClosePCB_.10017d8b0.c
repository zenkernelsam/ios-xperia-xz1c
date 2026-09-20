// -[DLWTcpStream detachAndClosePCB] @ 0x10017d8b0
void __cdecl -[DLWTcpStream detachAndClosePCB](DLWTcpStream *self, SEL a2)
{
  tcp_pcb *v3; // x19
  DLWLogger *v4; // x21
  NSNumber *v5; // x20

  v3 = -[DLWTcpStream pcb](self, "pcb");
  while ( -[DLWTcpStream pcb](self, "pcb") )
  {
    tcp_arg(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_err(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_recv(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_sent(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_poll(-[DLWTcpStream pcb](self, "pcb"), 0, 0);
    -[DLWTcpStream setPcb:](self, "setPcb:", 0);
  }
  if ( v3 && v3->var8 && (unsigned int)tcp_close(v3) )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("tcp stream <%@> tcp_close failed (%s)"), v5, "");
      objc_release(v5);
      objc_release(v4);
    }
    tcp_abort(v3);
  }
}
