// -[DLWScriptStream shouldIgnoreAsyncCallback] @ 0x10011773c
bool __cdecl -[DLWScriptStream shouldIgnoreAsyncCallback](DLWScriptStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x180) != 0;
}
