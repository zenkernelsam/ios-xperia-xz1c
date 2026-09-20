// -[DLWTestStream elapsedTime] @ 0x100053944
double __cdecl -[DLWTestStream elapsedTime](DLWTestStream *self, SEL a2)
{
  double Current; // d8
  double v4; // d0
  double v5; // d9

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWTestStream lastActive](self, "lastActive");
  v5 = Current - v4;
  -[DLWTestStream setLastActive:](self, "setLastActive:", Current);
  return v5;
}
