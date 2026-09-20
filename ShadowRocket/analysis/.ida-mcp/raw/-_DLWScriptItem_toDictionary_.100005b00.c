// -[DLWScriptItem toDictionary] @ 0x100005b00
// attributes: thunk
id __cdecl -[DLWScriptItem toDictionary](DLWScriptItem *self, SEL a2)
{
  return -[DLWScriptItem kv](self, "kv");
}
