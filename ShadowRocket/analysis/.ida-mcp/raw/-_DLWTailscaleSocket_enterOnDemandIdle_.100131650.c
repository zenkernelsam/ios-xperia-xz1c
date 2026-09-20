// -[DLWTailscaleSocket enterOnDemandIdle] @ 0x100131650
void __cdecl -[DLWTailscaleSocket enterOnDemandIdle](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v3; // w8
  double v4; // d0
  OS_dispatch_queue *v5; // x20
  DLWLogger *v6; // x20
  __int64 v7; // d0
  DLWTailscaleTCPConnection *controlConnection; // x0
  NSMutableDictionary *v9; // x21
  void *v10; // x22
  void *v11; // x23
  NSMutableDictionary *v12; // x21
  id v13; // x21
  void *v14; // x0
  void *v15; // x22
  __int64 v16; // x25
  void *i; // x27
  void *v18; // x23
  tailscale_client *tc; // x24
  DLWDispatchTimer *v20; // x22
  DLWDispatchTimer *v21; // x19
  __int128 v22; // [xsp+10h] [xbp-140h] BYREF
  __int128 v23; // [xsp+20h] [xbp-130h]
  __int128 v24; // [xsp+30h] [xbp-120h]
  __int128 v25; // [xsp+40h] [xbp-110h]
  _QWORD block[5]; // [xsp+50h] [xbp-100h] BYREF
  _BYTE v27[128]; // [xsp+78h] [xbp-D8h] BYREF

  if ( self->_lowPowerMode && !self->_onDemandIdle && self->_sessionStarted )
  {
    v3 = atomic_load((unsigned __int8 *)&self->_initialNetmapReady);
    if ( (v3 & 1) != 0 && !-[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic") )
    {
      -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
      if ( v4 >= 30.0 )
      {
        if ( self->_h2SessionCallDepth )
        {
          v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_100131A10;
          block[3] = &unk_100718448;
          block[4] = self;
          dispatch_async((dispatch_queue_t)v5, block);
        }
        else
        {
          self->_onDemandRouteSnapshotActive = 1;
          self->_onDemandIdle = 1;
          self->_routeRefreshRequired = 1;
          self->_tickFastMode = 0;
          self->_tickTimerParked = 1;
          self->_tickWireGuardDeadlineMode = 0;
          if ( byte_100804E10 == 1 )
          {
            v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
            -[DLWLogger log:format:](
              v6,
              "log:format:",
              2,
              CFSTR("tailscale: enter on-demand idle after %.0fs without traffic"),
              v7);
            objc_release(v6);
          }
          -[DLWTailscaleSocket closeUDP4Socket](self, "closeUDP4Socket");
          -[DLWTailscaleSocket closeUDP6Socket](self, "closeUDP6Socket");
          self->_localEndpointsReady = 0;
          -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
          v5 = objc_retain(self->_controlConnection);
          controlConnection = self->_controlConnection;
          self->_controlConnection = 0;
          objc_release(controlConnection);
          -[OS_dispatch_queue setDelegate:](v5, "setDelegate:", 0);
          -[OS_dispatch_queue close](v5, "close");
          v9 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
          v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v9, "allValues"));
          v11 = objc_msgSend(v10, "copy");
          objc_release(v10);
          objc_release(v9);
          v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
          -[NSMutableDictionary removeAllObjects](v12, "removeAllObjects");
          objc_release(v12);
          v24 = 0u;
          v25 = 0u;
          v22 = 0u;
          v23 = 0u;
          v13 = objc_retain(v11);
          v14 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v22, v27, 16);
          if ( v14 )
          {
            v15 = v14;
            v16 = *(_QWORD *)v23;
            do
            {
              for ( i = 0; i != v15; i = (char *)i + 1 )
              {
                if ( *(_QWORD *)v23 != v16 )
                  objc_enumerationMutation(v13);
                v18 = *(void **)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)i);
                objc_msgSend(v18, "setDelegate:", 0);
                objc_msgSend(v18, "close");
                tc = self->_tc;
                if ( tc )
                  tailscale_client_tcp_suspended(tc, objc_msgSend(v18, "connId"));
              }
              v15 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v22, v27, 16);
            }
            while ( v15 );
          }
          objc_release(v13);
          -[DLWTailscaleSocket resetControlPlaneForReconnect](self, "resetControlPlaneForReconnect");
          self->_controlReconnectScheduled = 0;
          v20 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlReconnectTimer](self, "controlReconnectTimer"));
          -[DLWDispatchTimer startAtForever](v20, "startAtForever");
          objc_release(v20);
          self->_controlReconnectDeferredForIdle = 1;
          v21 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
          -[DLWDispatchTimer startAtForever](v21, "startAtForever");
          objc_release(v21);
          objc_release(v13);
        }
        objc_release(v5);
      }
    }
  }
}
