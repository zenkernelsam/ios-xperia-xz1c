// -[DLWIcmpTunnel close] @ 0x100046a8c size=0xa4
void __cdecl -[DLWIcmpTunnel close](DLWIcmpTunnel *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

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
}