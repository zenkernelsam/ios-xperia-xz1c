// -[DLWTcpSocket clearTransportImmediately] @ 0x10015c4a0
void __cdecl -[DLWTcpSocket clearTransportImmediately](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWMuxSocket *v4; // x20
  DLWQuicSocket *v5; // x20
  NWTCPConnection *v6; // x20
  NWTCPConnection *v7; // x20
  NWTCPConnection *v8; // x20
  DLWLwipSocket *v9; // x20
  OS_nw_connection *v10; // x20
  OS_nw_connection *v11; // x20
  OS_nw_connection *v12; // x20
  OS_nw_connection *v13; // x20
  DLWQuicSocket *v14; // x20
  GCDAsyncSocket *v15; // x20

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 > 3 )
  {
    if ( v3 == 4 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
      objc_release(v14);
      if ( !v14 )
        return;
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
      -[DLWTcpSocket setQuic:](self, "setQuic:", 0);
      goto LABEL_18;
    }
    if ( v3 != 5 )
    {
LABEL_10:
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      objc_release(v9);
      if ( v9 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
        -[DLWTcpSocket setLwipSocket:](self, "setLwipSocket:", 0);
      }
      else
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        objc_release(v15);
        if ( !v15 )
          return;
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        -[DLWTcpSocket setInnerSocket:](self, "setInnerSocket:", 0);
      }
      goto LABEL_18;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
      -[NWTCPConnection removeObserver:forKeyPath:context:](
        v7,
        "removeObserver:forKeyPath:context:",
        self,
        CFSTR("state"),
        off_1007E8490);
      objc_release(v7);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
      -[NWTCPConnection cancel](v8, "cancel");
      objc_release(v8);
      -[DLWTcpSocket setTun:](self, "setTun:", 0);
    }
  }
  else
  {
    if ( v3 != 1 )
    {
      if ( v3 == 2 )
      {
        v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
        objc_release(v4);
        if ( !v4 )
          return;
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
        -[DLWTcpSocket setMux:](self, "setMux:", 0);
LABEL_18:
        -[DLWTcpSocket releaseDetachedSocket:disconnect:](self, "releaseDetachedSocket:disconnect:", v5, 1);
        objc_release(v5);
        return;
      }
      goto LABEL_10;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
      nw_connection_set_state_changed_handler((nw_connection_t)v11, 0);
      objc_release(v11);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
      nw_connection_set_path_changed_handler((nw_connection_t)v12, 0);
      objc_release(v12);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
      nw_connection_force_cancel((nw_connection_t)v13);
      objc_release(v13);
      -[DLWTcpSocket setNw:](self, "setNw:", 0);
    }
  }
}
