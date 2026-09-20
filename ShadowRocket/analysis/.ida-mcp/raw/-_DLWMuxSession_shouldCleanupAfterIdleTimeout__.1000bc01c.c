// -[DLWMuxSession shouldCleanupAfterIdleTimeout:] @ 0x1000bc01c size=0x6c
bool __cdecl -[DLWMuxSession shouldCleanupAfterIdleTimeout:](DLWMuxSession *self, SEL a2, double a3)
{
  double v5; // d0
  bool result; // w0
  CFAbsoluteTime v7; // d8
  CFAbsoluteTime v8; // d0

  -[DLWMuxSession idleSince](self, "idleSince");
  result = 0;
  if ( a3 != 0.0 && v5 > 0.0 )
  {
    if ( -[DLWMuxSession canRefreshIdle](self, "canRefreshIdle") )
    {
      v7 = CFAbsoluteTimeGetCurrent() - a3;
      -[DLWMuxSession idleSince](self, "idleSince");
      return v8 < v7;
    }
    else
    {
      return 1;
    }
  }
  return result;
}