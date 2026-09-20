// -[DLWTailscaleSocket sendControlPlaintext:length:] @ 0x10013363c
void __cdecl -[DLWTailscaleSocket sendControlPlaintext:length:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  const char *v4; // x21
  unsigned __int64 v6; // x20
  __int64 v7; // x22
  __int64 v8; // x0
  DLWTailscaleTCPConnection *controlConnection; // x23
  NSData *v10; // x24
  DLWLogger *v11; // x20
  _BYTE v12[65535]; // [xsp+11h] [xbp-1005Fh] BYREF

  if ( a4 )
  {
    v4 = a3;
    if ( a3 )
    {
      if ( self->_controlConnection )
      {
        v6 = a4;
        while ( 1 )
        {
          v7 = v6 >= 0xFFEC ? 65516LL : v6;
          v8 = control_ts2021_client_encrypt(&self->_controlTransport, v4, v7, v12, 0xFFFF);
          if ( !v8 )
            break;
          controlConnection = self->_controlConnection;
          v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v12, v8));
          -[DLWTailscaleTCPConnection sendData:](controlConnection, "sendData:", v10);
          objc_release(v10);
          v4 += v7;
          v6 -= v7;
          if ( !v6 )
            return;
        }
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            0,
            CFSTR("tailscale: failed to encrypt control payload: %s"),
            control_ts2021_client_last_error(&self->_controlTransport));
          objc_release(v11);
        }
        -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control payload encryption failed"));
      }
    }
  }
}
