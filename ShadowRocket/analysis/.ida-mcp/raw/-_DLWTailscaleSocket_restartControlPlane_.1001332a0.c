// -[DLWTailscaleSocket restartControlPlane] @ 0x1001332a0
void __cdecl -[DLWTailscaleSocket restartControlPlane](DLWTailscaleSocket *self, SEL a2)
{
  control_client *var1; // x20
  NSString *v4; // x21
  DLWLogger *v5; // x20
  DLWLogger *v6; // x20

  if ( self->_sessionStarted && !self->_sessionDealloc && self->_tc )
  {
    -[DLWTailscaleSocket resetControlPlaneForReconnect](self, "resetControlPlaneForReconnect");
    var1 = self->_tc->var1;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlURL](self, "controlURL"));
    LOBYTE(var1) = control_start_ts2021_login(
                     (int)var1,
                     (char *)-[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String"));
    objc_release(v4);
    if ( ((unsigned __int8)var1 & 1) != 0 )
    {
      if ( byte_100804E10 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v5, "log:format:", 2, CFSTR("tailscale: reconnecting control plane"));
        objc_release(v5);
      }
      -[DLWTailscaleSocket startControlConnection](self, "startControlConnection");
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
    else
    {
      if ( byte_100804E10 )
      {
        v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v6,
          "log:format:",
          0,
          CFSTR("tailscale: failed to start TS2021 login during reconnect"));
        objc_release(v6);
      }
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control reconnect login start failed"));
    }
  }
}
