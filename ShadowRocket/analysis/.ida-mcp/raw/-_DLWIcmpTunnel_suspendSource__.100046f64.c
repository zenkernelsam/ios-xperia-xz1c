// -[DLWIcmpTunnel suspendSource:] @ 0x100046f64 size=0xe0
void __cdecl -[DLWIcmpTunnel suspendSource:](DLWIcmpTunnel *self, SEL a2, int a3)
{
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x0
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x19

  if ( -[DLWIcmpTunnel socketFD](self, "socketFD") == a3 )
  {
    if ( !-[DLWIcmpTunnel suspended](self, "suspended") )
    {
      -[DLWIcmpTunnel setSuspended:](self, "setSuspended:", 1);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source](self, "source"));
      objc_release(v5);
      if ( v5 )
      {
        v6 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source](self, "source"));
LABEL_9:
        v8 = v6;
        dispatch_suspend((dispatch_object_t)v6);
        objc_release(v8);
      }
    }
  }
  else if ( -[DLWIcmpTunnel socketFD6](self, "socketFD6") == a3 && !-[DLWIcmpTunnel suspended6](self, "suspended6") )
  {
    -[DLWIcmpTunnel setSuspended6:](self, "setSuspended6:", 1);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6"));
    objc_release(v7);
    if ( v7 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6"));
      goto LABEL_9;
    }
  }
}