// -[DLWUdpRuleMeta matchTime] @ 0x1001b59a4
double __cdecl -[DLWUdpRuleMeta matchTime](DLWUdpRuleMeta *self, SEL a2)
{
  double Current; // d8
  double v4; // d0
  double v5; // d9

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWUdpRuleMeta start](self, "start");
  v5 = Current - v4;
  -[DLWUdpRuleMeta setStart:](self, "setStart:", Current);
  return v5 * 1000000.0;
}
