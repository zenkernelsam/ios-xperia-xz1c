// -[DLWScriptRequest patch:callback:] @ 0x100016d14
void __cdecl -[DLWScriptRequest patch:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("PATCH"), a3, a4);
}
