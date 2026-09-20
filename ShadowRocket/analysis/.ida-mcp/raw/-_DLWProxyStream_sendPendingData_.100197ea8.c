// -[DLWProxyStream sendPendingData] @ 0x100197ea8
void __cdecl -[DLWProxyStream sendPendingData](DLWProxyStream *self, SEL a2)
{
  unsigned int v3; // w20
  unsigned int v4; // w0
  NSMutableData *v5; // x20
  NSUInteger v6; // x21
  NSMutableData *v7; // x20
  GCDAsyncSocket *v8; // x21

  -[DLWScriptStream sendScriptPendingData](self, "sendScriptPendingData");
  v3 = -[DLWBaseStream flags](self, "flags");
  v4 = -[DLWBaseStream flags](self, "flags");
  if ( (v3 & 0x80000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", v4 & 0xFFF7FFFF);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1000) == 0 )
    {
      if ( (-[DLWBaseStream flags](self, "flags") & 0x10000000) != 0 )
      {
        -[DLWProxyStream socks5ResponseConnectWithStatus:](self, "socks5ResponseConnectWithStatus:", 0);
        goto LABEL_10;
      }
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytes:length:](
               &OBJC_CLASS___NSData,
               "dataWithBytes:length:",
               "HTTP/1.1 200 Connection established\r\n\r\n",
               39));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      -[GCDAsyncSocket writeData:withTimeout:tag:](v8, "writeData:withTimeout:tag:", v7, -5, -1.0);
      objc_release(v8);
      goto LABEL_8;
    }
LABEL_9:
    -[DLWProxyStream processAndSendData](self, "processAndSendData");
    goto LABEL_10;
  }
  if ( (v4 & 0x800) != 0 )
    goto LABEL_9;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v6 = -[NSMutableData length](v5, "length");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
    -[DLWProxyStream sendDataToRemoteWithData:](self, "sendDataToRemoteWithData:", v7);
LABEL_8:
    objc_release(v7);
  }
LABEL_10:
  -[DLWProxyStream readLocalData](self, "readLocalData");
  -[DLWProxyStream readRemoteData](self, "readRemoteData");
}
