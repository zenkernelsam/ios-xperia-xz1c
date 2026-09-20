// -[DLWPacketTunnelProvider completePendingStartWithError:] @ 0x100186e38 size=0xb4
bool __cdecl -[DLWPacketTunnelProvider completePendingStartWithError:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x19
  DLWPacketTunnelProvider *v5; // x20
  void (__fastcall **v6)(void *, id); // x21

  v4 = objc_retain(a3);
  v5 = objc_retain(self);
  objc_sync_enter(v5);
  v6 = (void (__fastcall **)(void *, id))objc_retainAutoreleasedReturnValue(
                                           -[DLWPacketTunnelProvider pendingStartCompletion](
                                             v5,
                                             "pendingStartCompletion"));
  -[DLWPacketTunnelProvider setPendingStartCompletion:](v5, "setPendingStartCompletion:", 0);
  objc_sync_exit(v5);
  objc_release(v5);
  if ( v6 )
  {
    if ( !-[DLWPacketTunnelProvider isStopping](v5, "isStopping") )
      -[DLWPacketTunnelProvider cancelTunnelStartTimeout](v5, "cancelTunnelStartTimeout");
    v6[2](v6, v4);
  }
  objc_release(v6);
  objc_release(v4);
  return v6 != 0;
}