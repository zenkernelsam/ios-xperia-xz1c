// -[DLWTailscaleSocket processControlConnectionData:] @ 0x100135508
void __cdecl -[DLWTailscaleSocket processControlConnectionData:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x21
  NSData *v6; // x22
  char *v7; // x0
  char *v8; // x25
  void *v9; // x23
  __CFString *v10; // x24
  NSUInteger v11; // x0
  NSData *v12; // x0
  NSData *v13; // x25
  unsigned int v14; // w22
  NSUInteger v15; // x2
  int v16; // w0
  int i; // w1
  int v18; // w0
  NSData *v19; // x22
  DLWLogger *v20; // x22
  DLWLogger *v21; // x0
  DLWLogger *v22; // x25
  const __CFString *v23; // x8
  char v24[65516]; // [xsp+14h] [xbp-1004Ch] BYREF

  v4 = objc_retain(a3);
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_25;
  v5 = (NSData *)objc_retain(v4);
  if ( !self->_controlHTTPUpgraded )
  {
    -[NSMutableData appendData:](self->_controlHTTPBuffer, "appendData:", v5);
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", "\r\n\r\n", 4));
    v7 = (char *)-[NSMutableData rangeOfData:options:range:](
                   self->_controlHTTPBuffer,
                   "rangeOfData:options:range:",
                   v6,
                   0,
                   0,
                   -[NSMutableData length](self->_controlHTTPBuffer, "length"));
    if ( v7 == (char *)0x7FFFFFFFFFFFFFFFLL )
    {
LABEL_4:
      objc_release(v6);
      goto LABEL_24;
    }
    v8 = v7 + 4;
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](self->_controlHTTPBuffer, "subdataWithRange:", 0, v7 + 4));
    v10 = (__CFString *)objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v9, 4);
    if ( ((unsigned int)-[__CFString hasPrefix:](v10, "hasPrefix:", CFSTR("HTTP/1.1 101")) & 1) == 0
      && ((unsigned int)-[__CFString hasPrefix:](v10, "hasPrefix:", CFSTR("HTTP/1.0 101")) & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v22 = v21;
        v23 = CFSTR("<non-utf8>");
        if ( v10 )
          v23 = v10;
        -[DLWLogger log:format:](
          v21,
          "log:format:",
          0,
          CFSTR("tailscale: unexpected control upgrade response: %@"),
          v23);
        objc_release(v22);
      }
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control upgrade failed"));
      objc_release(v10);
      objc_release(v9);
      goto LABEL_4;
    }
    v11 = -[NSMutableData length](self->_controlHTTPBuffer, "length");
    if ( (char *)v11 == v8 )
      v12 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    else
      v12 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](self->_controlHTTPBuffer, "subdataWithRange:", v8, v11 - (_QWORD)v8));
    v13 = v12;
    objc_release(v5);
    self->_controlHTTPUpgraded = 1;
    -[NSMutableData setLength:](self->_controlHTTPBuffer, "setLength:", 0);
    objc_release(v10);
    objc_release(v9);
    objc_release(v6);
    v5 = v13;
  }
  v14 = (unsigned int)-[NSData bytes](objc_retainAutorelease(v5), "bytes");
  v15 = -[NSData length](v5, "length");
  v16 = (_DWORD)self + 440;
  for ( i = v14; ; i = 0 )
  {
    v18 = control_ts2021_client_process_input(v16, i, v15);
    if ( v18 > 1 )
    {
      if ( v18 == 2 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v24, 0));
        -[DLWTailscaleSocket processControlPlaintextBytes:](self, "processControlPlaintextBytes:", v19);
        objc_release(v19);
      }
      goto LABEL_20;
    }
    if ( v18 == 1 )
    {
      if ( !-[DLWTailscaleSocket setupHTTP2Session](self, "setupHTTP2Session") )
        goto LABEL_24;
      -[DLWTailscaleSocket flushHTTP2Outbound](self, "flushHTTP2Outbound");
      -[DLWTailscaleSocket sendRegisterRequest](self, "sendRegisterRequest");
      goto LABEL_20;
    }
    if ( v18 == -1 )
      break;
    if ( !v18 )
      goto LABEL_24;
LABEL_20:
    v16 = (_DWORD)self + 440;
    v15 = 0;
  }
  if ( byte_100804E10 == 1 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v20,
      "log:format:",
      0,
      CFSTR("tailscale: control transport error: %s"),
      control_ts2021_client_last_error(&self->_controlTransport));
    objc_release(v20);
  }
  -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control transport error"));
LABEL_24:
  objc_release(v5);
LABEL_25:
  objc_release(v4);
}
