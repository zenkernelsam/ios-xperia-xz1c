// -[DLWTestStream markResponseTime] @ 0x100053af0
void __cdecl -[DLWTestStream markResponseTime](DLWTestStream *self, SEL a2)
{
  double v3; // d0
  double v4; // d9
  double Current; // d8
  double v6; // d0
  double v7; // d0

  -[DLWTestStream responseTime](self, "responseTime");
  v4 = v3;
  Current = CFAbsoluteTimeGetCurrent();
  if ( v4 == 0.0 )
  {
    -[DLWTestStream requestStartTime](self, "requestStartTime");
    if ( v6 <= 0.0 )
      -[DLWTestStream lastActive](self, "lastActive");
    else
      -[DLWTestStream requestStartTime](self, "requestStartTime");
    -[DLWTestStream setResponseTime:](self, "setResponseTime:", Current - v7);
  }
  -[DLWTestStream setLastActive:](self, "setLastActive:", Current);
}
