// -[DLWIcmpTunnel close6] @ 0x100046b30 size=0x13c
void __cdecl -[DLWIcmpTunnel close6](DLWIcmpTunnel *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  NSMutableDictionary *v7; // x19

  if ( -[DLWIcmpTunnel socketFD](self, "socketFD") >= 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source](self, "source"));
    objc_release(v3);
    if ( v3 )
    {
      -[DLWIcmpTunnel resumeSource:](self, "resumeSource:", -[DLWIcmpTunnel socketFD](self, "socketFD"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source](self, "source"));
      dispatch_source_cancel((dispatch_source_t)v4);
      objc_release(v4);
      -[DLWIcmpTunnel setSource:](self, "setSource:", 0);
    }
    close(-[DLWIcmpTunnel socketFD](self, "socketFD"));
    -[DLWIcmpTunnel setSocketFD:](self, "setSocketFD:", 0xFFFFFFFFLL);
  }
  if ( -[DLWIcmpTunnel socketFD6](self, "socketFD6") >= 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6"));
    objc_release(v5);
    if ( v5 )
    {
      -[DLWIcmpTunnel resumeSource:](self, "resumeSource:", -[DLWIcmpTunnel socketFD6](self, "socketFD6"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6"));
      dispatch_source_cancel((dispatch_source_t)v6);
      objc_release(v6);
      -[DLWIcmpTunnel setSource6:](self, "setSource6:", 0);
    }
    close(-[DLWIcmpTunnel socketFD6](self, "socketFD6"));
    -[DLWIcmpTunnel setSocketFD6:](self, "setSocketFD6:", 0xFFFFFFFFLL);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel headers](self, "headers"));
  -[NSMutableDictionary removeAllObjects](v7, "removeAllObjects");
  objc_release(v7);
}