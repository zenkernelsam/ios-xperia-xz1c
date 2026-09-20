// -[DLWScriptRequest get:callback:] @ 0x100016cd8
void __cdecl -[DLWScriptRequest get:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("GET"), a3, a4);
}
