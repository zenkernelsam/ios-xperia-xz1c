// -[DLWWireguardSocket scheduleNextTickPacket] @ 0x10002ebac
void __cdecl -[DLWWireguardSocket scheduleNextTickPacket](DLWWireguardSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x0
  DLWDispatchTimer *v4; // x20
  unsigned int flags; // w22
  __int64 tick_time_ns; // x0
  __int64 v7; // x1
  unsigned __int64 v8; // x20
  DLWDispatchTimer *v9; // x20
  __int64 v10; // x21
  unsigned __int64 v11; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket tickTimer](self, "tickTimer"));
  v4 = v3;
  if ( v3 )
  {
    if ( self->tunnel )
    {
      flags = self->flags;
      if ( (flags & 4) == 0 )
      {
        objc_release(v3);
        if ( (flags & 2) == 0 )
          return;
        tick_time_ns = wireguard_next_tick_time_ns(self->tunnel);
        if ( tick_time_ns )
        {
          v8 = tick_time_ns;
          if ( tick_time_ns == -1 )
          {
            v9 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket tickTimer](self, "tickTimer"));
            -[DLWDispatchTimer startAtForever](v9, "startAtForever");
            objc_release(v9);
            return;
          }
          v11 = wireguard_sys_now_ns(tick_time_ns, v7);
          if ( v8 <= v11 )
            v10 = 1;
          else
            v10 = v8 - v11;
        }
        else
        {
          v10 = 1;
        }
        v4 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket tickTimer](self, "tickTimer"));
        -[DLWDispatchTimer startAfter:interval:leeway:](
          v4,
          "startAfter:interval:leeway:",
          v10,
          -1,
          +[DLWDispatchTimer adaptiveLeewayForDelay:](&OBJC_CLASS___DLWDispatchTimer, "adaptiveLeewayForDelay:", v10));
      }
    }
  }
  objc_release(v4);
}
