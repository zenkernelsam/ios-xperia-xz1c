// -[DLWTcpSocket tcp_closeWithError:] @ 0x10015ca44
void __cdecl -[DLWTcpSocket tcp_closeWithError:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int nw_flags; // w22
  int v6; // w0
  NWTCPConnection *v7; // x21
  NWTCPConnection *v8; // x21
  NWTCPConnection *v9; // x21
  DLWMuxSocket *v10; // x21
  _BOOL8 v11; // x21
  DLWLwipSocket *v12; // x22
  DLWLwipSocket *v13; // x21
  DLWQuicSocket *v14; // x21
  OS_nw_connection *v15; // x21
  OS_nw_connection *v16; // x21
  OS_nw_connection *v17; // x21
  OS_nw_connection *v18; // x21

  v4 = objc_retain(a3);
  nw_flags = self->nw_flags;
  if ( (nw_flags & 8) != 0 )
    goto LABEL_22;
  self->nw_flags = nw_flags | 8;
  v6 = -[DLWTcpSocket type](self, "type");
  if ( v6 > 2 )
  {
    if ( v6 == 3 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      objc_release(v13);
      if ( !v13 || -[DLWTcpSocket finalReleaseWaitingForDisconnect](self, "finalReleaseWaitingForDisconnect") )
        goto LABEL_22;
      v11 = (nw_flags & 4) == 0;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      -[DLWTcpSocket setLwipSocket:](self, "setLwipSocket:", 0);
    }
    else
    {
      if ( v6 != 4 )
      {
        if ( v6 == 5 )
        {
          v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
          objc_release(v7);
          if ( v7 )
          {
            v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
            -[NWTCPConnection removeObserver:forKeyPath:context:](
              v8,
              "removeObserver:forKeyPath:context:",
              self,
              CFSTR("state"),
              off_1007E8490);
            objc_release(v8);
            v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
            -[NWTCPConnection cancel](v9, "cancel");
            objc_release(v9);
            -[DLWTcpSocket setTun:](self, "setTun:", 0);
          }
        }
        goto LABEL_22;
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
      objc_release(v14);
      if ( !v14 || -[DLWTcpSocket finalReleaseWaitingForDisconnect](self, "finalReleaseWaitingForDisconnect") )
        goto LABEL_22;
      v11 = (nw_flags & 4) == 0;
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
      -[DLWTcpSocket setQuic:](self, "setQuic:", 0);
    }
LABEL_19:
    -[DLWTcpSocket releaseDetachedSocket:disconnect:](self, "releaseDetachedSocket:disconnect:", v12, v11);
    objc_release(v12);
    goto LABEL_22;
  }
  if ( v6 != 1 )
  {
    if ( v6 != 2 )
      goto LABEL_22;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    objc_release(v10);
    if ( !v10 || -[DLWTcpSocket finalReleaseWaitingForDisconnect](self, "finalReleaseWaitingForDisconnect") )
      goto LABEL_22;
    v11 = (nw_flags & 4) == 0;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    -[DLWTcpSocket setMux:](self, "setMux:", 0);
    goto LABEL_19;
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  objc_release(v15);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    nw_connection_set_state_changed_handler((nw_connection_t)v16, 0);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    nw_connection_set_path_changed_handler((nw_connection_t)v17, 0);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
    nw_connection_force_cancel((nw_connection_t)v18);
    objc_release(v18);
    -[DLWTcpSocket setNw:](self, "setNw:", 0);
  }
LABEL_22:
  objc_release(v4);
}
