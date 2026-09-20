// -[DLWMieruSession scheduleTrafficPatternWriteDelayIfNeeded] @ 0x10009ce20 size=0xb8
bool __cdecl -[DLWMieruSession scheduleTrafficPatternWriteDelayIfNeeded](DLWMieruSession *self, SEL a2)
{
  NSData *v3; // x20
  DLWMieruTrafficPattern *v4; // x21
  unsigned __int64 v5; // x20
  uint32_t v6; // w0
  uint32_t v7; // w20
  id v8; // x19

  if ( !-[DLWMieruSession closed](self, "closed")
    && (v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternPendingWire](self, "trafficPatternPendingWire")),
        objc_release(v3),
        v3)
    && (v4 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPattern](self, "trafficPattern")),
        v5 = -[DLWMieruTrafficPattern tcpFragmentMaxSleepMS](v4, "tcpFragmentMaxSleepMS"),
        objc_release(v4),
        v5) )
  {
    v6 = arc4random_uniform(v5 + 1);
    if ( v6 )
    {
      v7 = v6;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternTimer](self, "trafficPatternTimer"));
      objc_msgSend(v8, "startAfter:", 1000000LL * v7);
      objc_release(v8);
      LOBYTE(v6) = 1;
    }
  }
  else
  {
    LOBYTE(v6) = 0;
  }
  return v6;
}