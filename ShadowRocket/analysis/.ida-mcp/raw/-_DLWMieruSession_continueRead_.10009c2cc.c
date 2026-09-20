// -[DLWMieruSession continueRead] @ 0x10009c2cc size=0x158
void __cdecl -[DLWMieruSession continueRead](DLWMieruSession *self, SEL a2)
{
  NSMutableData *v3; // x22
  NSUInteger v4; // x20
  unsigned __int64 v5; // x21
  DLWChainSocket *v6; // x22
  unsigned int v7; // w23
  DLWChainSocket *v8; // x20
  NSMutableData *v9; // x21
  NSMutableData *v10; // x19

  if ( !-[DLWMieruSession udpTransport](self, "udpTransport") )
  {
    if ( -[DLWMieruSession validateIncomingBufferState](self, "validateIncomingBufferState") )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
      v4 = -[NSMutableData length](v3, "length");
      v5 = -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
      objc_release(v3);
      if ( !-[DLWMieruSession reading](self, "reading") && !-[DLWMieruSession closed](self, "closed") )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
        v7 = -[DLWChainSocket isConnected](v6, "isConnected");
        objc_release(v6);
        if ( v7 )
        {
          if ( !((v4 - v5) >> 16) )
          {
            -[DLWMieruSession prepareIncomingBufferForAppendingLength:](
              self,
              "prepareIncomingBufferForAppendingLength:",
              4096);
            -[DLWMieruSession setReading:](self, "setReading:", 1);
            v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
            v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
            v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
            -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
              v8,
              "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
              v9,
              -[NSMutableData length](v10, "length"),
              4096,
              0,
              -1.0);
            objc_release(v10);
            objc_release(v9);
            objc_release(v8);
          }
        }
      }
    }
  }
}