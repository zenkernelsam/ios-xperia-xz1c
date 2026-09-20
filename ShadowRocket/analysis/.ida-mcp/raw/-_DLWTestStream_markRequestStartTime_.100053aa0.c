// -[DLWTestStream markRequestStartTime] @ 0x100053aa0
void __cdecl -[DLWTestStream markRequestStartTime](DLWTestStream *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWTestStream requestStartTime](self, "requestStartTime");
  if ( v4 == 0.0 )
    -[DLWTestStream setRequestStartTime:](self, "setRequestStartTime:", Current);
  -[DLWTestStream setLastActive:](self, "setLastActive:", Current);
}
