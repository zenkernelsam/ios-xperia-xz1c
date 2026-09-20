// -[DLWTailscaleSocket tailscaleTCPConnectionDidClose:] @ 0x10013b108
void __cdecl -[DLWTailscaleSocket tailscaleTCPConnectionDidClose:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  DLWTailscaleTCPConnection *v4; // x19
  DLWTailscaleTCPConnection *controlConnection; // x0
  NSMutableDictionary *v6; // x21
  NSNumber *v7; // x22
  tailscale_client *tc; // x20
  DLWLogger *v9; // x21
  __int64 v10; // d0
  __int64 v11; // d8
  __int64 v12; // d0
  DLWLogger *v13; // x21
  __int64 v14; // d0
  __int64 v15; // d8
  __int64 v16; // d0

  v4 = (DLWTailscaleTCPConnection *)objc_retain(a3);
  controlConnection = self->_controlConnection;
  if ( controlConnection == v4 )
  {
    self->_controlConnection = 0;
    objc_release(controlConnection);
    -[DLWTailscaleSocket stopControlWatchdogTimer](self, "stopControlWatchdogTimer");
    if ( self->_sessionStarted && !self->_sessionDealloc )
    {
      if ( -[DLWTailscaleSocket shouldDeferControlReconnectForDemandIdle](
             self,
             "shouldDeferControlReconnectForDemandIdle") )
      {
        self->_controlReconnectDeferredForIdle = 1;
        if ( byte_100804E10 == 1 )
        {
          v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
          v11 = v10;
          -[DLWTailscaleSocket tickIdleAge](self, "tickIdleAge");
          -[DLWLogger log:format:](
            v9,
            "log:format:",
            1,
            CFSTR("tailscale: control connection closed during iOS idle, deferring reconnect, tunnel idle age => %.0fs, tick age => %.0fs"),
            v11,
            v12);
          objc_release(v9);
        }
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
          v15 = v14;
          -[DLWTailscaleSocket tickIdleAge](self, "tickIdleAge");
          -[DLWLogger log:format:](
            v13,
            "log:format:",
            1,
            CFSTR("tailscale: control connection closed, scheduling reconnect, tunnel idle age => %.0fs, tick age => %.0fs"),
            v15,
            v16);
          objc_release(v13);
        }
        -[DLWTailscaleSocket scheduleControlReconnect](self, "scheduleControlReconnect");
      }
    }
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithInt:](
             &OBJC_CLASS___NSNumber,
             "numberWithInt:",
             -[DLWTailscaleTCPConnection connId](v4, "connId")));
    -[NSMutableDictionary removeObjectForKey:](v6, "removeObjectForKey:", v7);
    objc_release(v7);
    objc_release(v6);
    tc = self->_tc;
    if ( tc )
      tailscale_client_tcp_closed(tc, -[DLWTailscaleTCPConnection connId](v4, "connId"), 1);
  }
  objc_release(v4);
}
