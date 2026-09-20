// -[DLWTailscaleSocket onStateChange:authUrl:] @ 0x10013a60c
void __cdecl -[DLWTailscaleSocket onStateChange:authUrl:](DLWTailscaleSocket *self, SEL a2, int a3, const char *a4)
{
  NSString *v7; // x22
  NSString *authURL; // x0
  DLWLogger *v9; // x20
  DLWLogger *v10; // x0
  DLWLogger *v11; // x21
  const char *v12; // x8

  if ( a4 )
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", a4));
  else
    v7 = 0;
  objc_storeStrong((id *)&self->_authURL, v7);
  if ( a4 )
    objc_release(v7);
  if ( a3 == 4 )
  {
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    authURL = self->_authURL;
    self->_authURL = 0;
    objc_release(authURL);
    -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](self, "prepareUDPTransportForCurrentNetwork");
    atomic_store(1u, (unsigned __int8 *)&self->_tailscaleRunning);
    -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v9, "log:format:", 2, CFSTR("tailscale: connected to network"));
      objc_release(v9);
    }
    if ( -[DLWTailscaleSocket hasExitNodeRouting](self, "hasExitNodeRouting")
      && self->_tc
      && (!self->_lowPowerMode || -[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic")) )
    {
      -[DLWTailscaleSocket ensureExitNodeTunnel](self, "ensureExitNodeTunnel");
    }
    if ( -[DLWTailscaleSocket shouldRetryPendingPackets](self, "shouldRetryPendingPackets") )
      -[DLWTailscaleSocket sendPendingPackets](self, "sendPendingPackets");
  }
  else
  {
    atomic_store(0, (unsigned __int8 *)&self->_tailscaleRunning);
    -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
    if ( a3 == 2 && byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = v10;
      v12 = "";
      if ( a4 )
        v12 = a4;
      -[DLWLogger log:format:](v10, "log:format:", 1, CFSTR("tailscale: needs auth: %s"), v12);
      objc_release(v11);
    }
  }
  -[DLWTailscaleSocket updateTickTimerMode](self, "updateTickTimerMode");
}
