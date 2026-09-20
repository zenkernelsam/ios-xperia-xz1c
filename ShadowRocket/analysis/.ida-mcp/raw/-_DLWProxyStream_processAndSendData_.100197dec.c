// -[DLWProxyStream processAndSendData] @ 0x100197dec
void __cdecl -[DLWProxyStream processAndSendData](DLWProxyStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSMutableData *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
    if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v5);
    }
    else
    {
      if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
        -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v5);
      -[DLWProxyStream sendDataToRemoteWithData:](self, "sendDataToRemoteWithData:", v5);
    }
    objc_release(v5);
  }
}
