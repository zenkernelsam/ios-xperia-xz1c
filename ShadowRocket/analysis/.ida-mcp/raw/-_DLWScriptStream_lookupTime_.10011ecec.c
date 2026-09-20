// -[DLWScriptStream lookupTime] @ 0x10011ecec
double __cdecl -[DLWScriptStream lookupTime](DLWScriptStream *self, SEL a2)
{
  double Current; // d8
  double v4; // d0
  double v5; // d9

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWScriptStream connectTime](self, "connectTime");
  v5 = Current - v4;
  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", Current);
  return v5 * 1000.0;
}
