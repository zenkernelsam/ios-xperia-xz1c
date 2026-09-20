// -[DLWTcpStream tcpClientError:] @ 0x100180348
void __cdecl -[DLWTcpStream tcpClientError:](DLWTcpStream *self, SEL a2, char a3)
{
  int v3; // w20
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  id v7; // x23
  DLWTcpStream *v8; // x0

  v3 = a3;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream debugDestination](self, "debugDestination"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> local tcp error => %@ error => %s, state => %d"),
      v6,
      v7,
      "",
      *((unsigned int *)-[DLWTcpStream pcb](self, "pcb") + 18));
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v8 = self;
  if ( v3 == -13 )
  {
    -[DLWTcpStream setPcb:](self, "setPcb:", 0);
  }
  else
  {
    while ( -[DLWTcpStream pcb](v8, "pcb") )
    {
      tcp_arg(-[DLWTcpStream pcb](self, "pcb"), 0);
      tcp_err(-[DLWTcpStream pcb](self, "pcb"), 0);
      tcp_recv(-[DLWTcpStream pcb](self, "pcb"), 0);
      tcp_sent(-[DLWTcpStream pcb](self, "pcb"), 0);
      tcp_poll(-[DLWTcpStream pcb](self, "pcb"), 0, 0);
      -[DLWTcpStream setPcb:](self, "setPcb:", 0);
      v8 = self;
    }
  }
  -[DLWTcpStream close](self, "close");
}
