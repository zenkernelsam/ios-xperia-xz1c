// -[DLWScriptStream establishTime] @ 0x10011ed80
double __cdecl -[DLWScriptStream establishTime](DLWScriptStream *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWScriptStream connectTime](self, "connectTime");
  return (Current - v4) * 1000.0;
}
