// -[DLWOpenConnectSocket continueRead] @ 0x100122ed0
void __cdecl -[DLWOpenConnectSocket continueRead](DLWOpenConnectSocket *self, SEL a2)
{
  DLWChainSocket *v3; // x19
  NSUInteger v4; // x21
  unsigned int v5; // w21
  DLWChainSocket *v6; // x0
  NSMutableData *readBuffer; // x20
  void *v8; // x3
  double v9; // d0
  NSMutableData *v10; // x2

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  if ( v3 && !-[DLWOpenConnectSocket reading](self, "reading") )
  {
    v4 = -[NSMutableData length](self->readBuffer, "length");
    objc_release(v3);
    if ( v4 > 0x10000 )
      return;
    -[DLWOpenConnectSocket setReading:](self, "setReading:", 1);
    v5 = -[DLWOpenConnectSocket sessionState](self, "sessionState");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
    v3 = v6;
    if ( v5 == 5 )
    {
      readBuffer = self->readBuffer;
      v8 = -[NSMutableData length](readBuffer, "length");
      v9 = -1.0;
      v6 = v3;
      v10 = readBuffer;
    }
    else
    {
      v9 = -1.0;
      v10 = 0;
      v8 = 0;
    }
    -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
      v6,
      "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
      v10,
      v8,
      4096,
      0,
      v9);
  }
  objc_release(v3);
}
