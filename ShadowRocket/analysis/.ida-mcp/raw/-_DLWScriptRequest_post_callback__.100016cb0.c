// -[DLWScriptRequest post:callback:] @ 0x100016cb0
void __cdecl -[DLWScriptRequest post:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("POST"), a3, a4);
}
