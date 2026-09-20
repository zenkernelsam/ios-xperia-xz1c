// -[DLWScriptMessage elapsed] @ 0x1001ae300
unsigned int __cdecl -[DLWScriptMessage elapsed](DLWScriptMessage *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWScriptMessage lastActive](self, "lastActive");
  return (unsigned int)((Current - v4) * 1000.0);
}
