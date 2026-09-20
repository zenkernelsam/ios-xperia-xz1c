// +[DLWScriptItem isOnScriptQueue] @ 0x100004bbc
bool __cdecl +[DLWScriptItem isOnScriptQueue](id a1, SEL a2)
{
  void *v2; // x19

  v2 = off_1007E6B58;
  return dispatch_get_specific(off_1007E6B58) == v2;
}
