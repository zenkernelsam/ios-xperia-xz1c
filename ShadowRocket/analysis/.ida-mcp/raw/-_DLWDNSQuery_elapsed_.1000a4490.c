// -[DLWDNSQuery elapsed] @ 0x1000a4490
unsigned int __cdecl -[DLWDNSQuery elapsed](DLWDNSQuery *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWDNSQuery since](self, "since");
  return (unsigned int)((Current - v4) * 1000.0);
}
