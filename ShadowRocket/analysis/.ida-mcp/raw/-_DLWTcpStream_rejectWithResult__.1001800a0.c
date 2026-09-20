// -[DLWTcpStream rejectWithResult:] @ 0x1001800a0
void __cdecl -[DLWTcpStream rejectWithResult:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  id v7; // x23
  id v8; // x0
  void *v9; // x21
  OpenSSLContext *mitmSSLRef; // x23
  void *v11; // x22
  void *v12; // x3
  DLWNetworkUsage *v13; // x20

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream debugDestination](self, "debugDestination"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tcp stream <%@> reject => %@"), v6, v7);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
  if ( self->mitmSSLRef || (-[DLWBaseStream flags](self, "flags") & 0x81000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectDataWithResult:](self, "rejectDataWithResult:", v4));
    v9 = v8;
    if ( v8 )
    {
      mitmSSLRef = self->mitmSSLRef;
      v11 = objc_msgSend(objc_retainAutorelease(v8), "bytes");
      v12 = objc_msgSend(v9, "length");
      if ( mitmSSLRef )
        -[DLWTcpStream mitmSendToClientWithBytes:length:](self, "mitmSendToClientWithBytes:length:", v11, v12);
      else
        -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", v11, v12);
    }
    else
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000);
    }
    -[DLWTcpStream updateRequestInfo](self, "updateRequestInfo");
    objc_release(v9);
  }
  else if ( (unsigned int)objc_msgSend(v4, "isRejectDrop") )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000);
  }
  else
  {
    -[DLWTcpStream close](self, "close");
  }
  v13 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage reject](v13, "reject");
  objc_release(v13);
  objc_release(v4);
}
