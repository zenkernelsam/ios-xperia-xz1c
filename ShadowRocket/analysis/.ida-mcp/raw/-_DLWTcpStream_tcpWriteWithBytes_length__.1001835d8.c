// -[DLWTcpStream tcpWriteWithBytes:length:] @ 0x1001835d8
unsigned __int64 __cdecl -[DLWTcpStream tcpWriteWithBytes:length:](
        DLWTcpStream *self,
        SEL a2,
        const void *a3,
        unsigned __int64 var41)
{
  tcp_pcb *v7; // x0
  DLWLogger *v8; // x20
  NSNumber *v9; // x21
  DLWLogger *v10; // x20
  NSNumber *v11; // x21

  v7 = -[DLWTcpStream pcb](self, "pcb");
  if ( !v7->var41 )
    return 0;
  if ( v7->var41 < var41 )
    var41 = v7->var41;
  -[DLWTcpStream setRemainWriteLength:](
    self,
    "setRemainWriteLength:",
    (char *)-[DLWTcpStream remainWriteLength](self, "remainWriteLength") + var41);
  if ( (unsigned int)tcp_write(-[DLWTcpStream pcb](self, "pcb"), a3, var41, 1) )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("tcp stream <%@> tcp_write failed (%s)"), v9, "");
      objc_release(v9);
      objc_release(v8);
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
LABEL_15:
    -[DLWTcpStream close](self, "close");
    return 0;
  }
  if ( (unsigned int)tcp_output(-[DLWTcpStream pcb](self, "pcb")) )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("tcp stream <%@> tcp_output failed (%s)"), v11, "");
      objc_release(v11);
      objc_release(v10);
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
    goto LABEL_15;
  }
  return var41;
}
