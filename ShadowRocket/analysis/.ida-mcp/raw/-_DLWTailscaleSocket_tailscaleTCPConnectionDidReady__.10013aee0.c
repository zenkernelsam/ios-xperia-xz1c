// -[DLWTailscaleSocket tailscaleTCPConnectionDidReady:] @ 0x10013aee0
void __cdecl -[DLWTailscaleSocket tailscaleTCPConnectionDidReady:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  DLWTailscaleTCPConnection *v4; // x19
  __int64 v5; // x0
  NSData *v6; // x20
  DLWLogger *v7; // x21
  _BYTE v8[2048]; // [xsp+8h] [xbp-828h] BYREF

  v4 = (DLWTailscaleTCPConnection *)objc_retain(a3);
  if ( self->_controlConnection == v4 )
  {
    v5 = control_ts2021_client_build_upgrade_request(
           &self->_controlTransport,
           -[NSString UTF8String](self->_controlAuthority, "UTF8String"),
           v8,
           2048);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v8, v5));
      -[DLWTailscaleTCPConnection sendData:](v4, "sendData:", v6);
      objc_release(v6);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v7, "log:format:", 0, CFSTR("tailscale: failed to build TS2021 upgrade request"));
        objc_release(v7);
      }
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control upgrade request build failed"));
    }
  }
  objc_release(v4);
}
