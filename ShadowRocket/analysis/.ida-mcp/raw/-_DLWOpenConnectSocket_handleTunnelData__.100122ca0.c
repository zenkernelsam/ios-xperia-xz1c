// -[DLWOpenConnectSocket handleTunnelData:] @ 0x100122ca0 size=0x230
bool __cdecl -[DLWOpenConnectSocket handleTunnelData:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  DLWHTTPMessage *v4; // x20
  unsigned int v5; // w21
  DLWLogger *v6; // x20
  NSString *v7; // x21
  DLWHTTPMessage *v8; // x20
  void *v9; // x21
  bool v10; // w20
  NSString *v11; // x21
  NSUInteger v12; // x22
  DLWHTTPMessage *v13; // x22
  DLWHTTPMessage *v14; // x21
  NSString *v15; // x22

  -[DLWOpenConnectSocket appendHTTPResponseData:](self, "appendHTTPResponseData:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v5 = -[DLWHTTPMessage isHeaderComplete](v4, "isHeaderComplete");
  objc_release(v4);
  if ( !v5 )
    return 1;
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("openconnect <%@> tunnel headers complete"), v7);
    objc_release(v7);
    objc_release(v6);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v9 = -[DLWHTTPMessage statusCode](v8, "statusCode");
  objc_release(v8);
  v10 = v9 == (void *)200;
  if ( v9 == (void *)200 )
  {
    -[DLWOpenConnectSocket applyTunnelConfigurationFromResponse](self, "applyTunnelConfigurationFromResponse");
    -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 5);
    if ( -[DLWOpenConnectSocket dtlsPort](self, "dtlsPort") )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSessionID](self, "dtlsSessionID"));
      v12 = -[NSString length](v11, "length");
      objc_release(v11);
      if ( v12 )
        -[DLWOpenConnectSocket setupDTLSConnection](self, "setupDTLSConnection");
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage body](v13, "body"));
    objc_release(v13);
    if ( v14 && -[DLWHTTPMessage length](v14, "length") )
      -[NSMutableData appendData:](self->readBuffer, "appendData:", v14);
    -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", 0);
    -[DLWOpenConnectSocket setupTimer](self, "setupTimer");
    -[DLWLowSocket sendPendingPackets](self, "sendPendingPackets");
    if ( -[NSMutableData length](self->readBuffer, "length") )
      -[DLWOpenConnectSocket processCSTPBuffer](self, "processCSTPBuffer");
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("failed to parse tunnel config or non-200 status: %ld"),
              -[DLWHTTPMessage statusCode](v14, "statusCode")));
    -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", v15);
    objc_release(v15);
  }
  objc_release(v14);
  return v10;
}