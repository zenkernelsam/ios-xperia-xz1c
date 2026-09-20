// -[DLWTcpStream tcpClientDidSentDataWithLength:] @ 0x100180eac
void __cdecl -[DLWTcpStream tcpClientDidSentDataWithLength:](DLWTcpStream *self, SEL a2, signed __int64 a3)
{
  DLWHTTP2MitmSession *v4; // x20
  NSMutableData *v5; // x20
  int v6; // w21
  DLWHTTP2MitmSession *v7; // x19
  DLWLogger *v8; // x20
  NSNumber *v9; // x21
  NSMutableData *v10; // x20
  NSUInteger v11; // x21

  -[DLWTcpStream setRemainWriteLength:](
    self,
    "setRemainWriteLength:",
    (char *)-[DLWTcpStream remainWriteLength](self, "remainWriteLength") - a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
    if ( -[NSMutableData length](v5, "length") && -[DLWTcpStream pcb](self, "pcb") )
    {
      v6 = *((unsigned __int16 *)-[DLWTcpStream pcb](self, "pcb") + 78);
      objc_release(v5);
      if ( v6 )
        -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", 0, 0);
    }
    else
    {
      objc_release(v5);
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
    -[DLWHTTP2MitmSession resumeSendingDataToClient](v7, "resumeSendingDataToClient");
    objc_release(v7);
    return;
  }
  if ( !-[DLWTcpStream pcb](self, "pcb") )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("tcp stream <%@> local tcp was closed"), v9);
      objc_release(v9);
      objc_release(v8);
    }
    goto LABEL_16;
  }
  if ( -[DLWTcpStream remainWriteLength](self, "remainWriteLength") > 0 )
    return;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
  v11 = -[NSMutableData length](v10, "length");
  objc_release(v10);
  if ( v11 )
  {
    -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", 0, 0);
    return;
  }
  if ( ((unsigned __int8)-[DLWBaseStream flags](self, "flags") & 0x81) != 0 )
  {
LABEL_16:
    -[DLWTcpStream dequeueStream](self, "dequeueStream");
    return;
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x200) != 0 )
  {
    -[DLWTcpStream sendPendingData](self, "sendPendingData");
    -[DLWTcpStream readSocketData](self, "readSocketData");
  }
}
