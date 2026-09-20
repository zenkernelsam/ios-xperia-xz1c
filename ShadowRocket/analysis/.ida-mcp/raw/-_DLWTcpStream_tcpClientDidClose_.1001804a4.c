// -[DLWTcpStream tcpClientDidClose] @ 0x1001804a4
void __cdecl -[DLWTcpStream tcpClientDidClose](DLWTcpStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSNumber *v4; // x21
  id v5; // x22
  __int64 v6; // x23
  __int64 v7; // d0

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream debugDestination](self, "debugDestination"));
    v6 = *((unsigned int *)-[DLWTcpStream pcb](self, "pcb") + 18);
    -[DLWScriptStream activeTime](self, "activeTime");
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> local tcp did close => %@, state => %d, cost => %f ms"),
      v4,
      v5,
      v6,
      v7);
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
  }
  while ( -[DLWTcpStream pcb](self, "pcb") )
  {
    tcp_arg(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_err(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_recv(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_sent(-[DLWTcpStream pcb](self, "pcb"), 0);
    tcp_poll(-[DLWTcpStream pcb](self, "pcb"), 0, 0);
    -[DLWTcpStream setPcb:](self, "setPcb:", 0);
  }
  -[DLWTcpStream close](self, "close");
}
