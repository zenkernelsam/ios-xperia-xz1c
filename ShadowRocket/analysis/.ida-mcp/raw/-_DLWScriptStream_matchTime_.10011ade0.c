// -[DLWScriptStream matchTime] @ 0x10011ade0
double __cdecl -[DLWScriptStream matchTime](DLWScriptStream *self, SEL a2)
{
  double v2; // d0

  -[DLWScriptStream lookupTime](self, "lookupTime");
  return v2 * 1000.0;
}
