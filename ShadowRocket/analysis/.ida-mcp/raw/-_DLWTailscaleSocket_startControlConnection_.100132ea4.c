// -[DLWTailscaleSocket startControlConnection] @ 0x100132ea4
void __cdecl -[DLWTailscaleSocket startControlConnection](DLWTailscaleSocket *self, SEL a2)
{
  DLWTailscaleTCPConnection *v3; // x20
  NSString *controlHost; // x21
  __int64 controlPort; // x22
  _BOOL8 controlUsesTLS; // x23
  OS_dispatch_queue *v7; // x24
  DLWTailscaleTCPConnection *v8; // x0
  DLWTailscaleTCPConnection *controlConnection; // x8
  DLWLogger *v10; // x20
  __int64 v11; // [xsp+0h] [xbp-40h]

  if ( (control_ts2021_client_init(&self->_controlTransport, 121, self->_serverPublicKey, &self->_keys) & 1) != 0 )
  {
    v3 = objc_alloc(&OBJC_CLASS___DLWTailscaleTCPConnection);
    controlHost = self->_controlHost;
    controlPort = self->_controlPort;
    controlUsesTLS = self->_controlUsesTLS;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    LOBYTE(v11) = 0;
    v8 = -[DLWTailscaleTCPConnection initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:](
           v3,
           "initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:",
           1,
           controlHost,
           controlPort,
           0,
           0,
           controlUsesTLS,
           v11,
           v7);
    controlConnection = self->_controlConnection;
    self->_controlConnection = v8;
    objc_release(controlConnection);
    objc_release(v7);
    -[DLWTailscaleTCPConnection setDelegate:](self->_controlConnection, "setDelegate:", self);
    -[DLWTailscaleTCPConnection start](self->_controlConnection, "start");
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 0, CFSTR("tailscale: failed to initialize TS2021 control transport"));
      objc_release(v10);
    }
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control transport init failed"));
  }
}
