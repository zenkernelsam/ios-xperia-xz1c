// -[DLWScriptStream activeTime] @ 0x10011ed3c
double __cdecl -[DLWScriptStream activeTime](DLWScriptStream *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWScriptStream startTime](self, "startTime");
  return (Current - v4) * 1000.0;
}
