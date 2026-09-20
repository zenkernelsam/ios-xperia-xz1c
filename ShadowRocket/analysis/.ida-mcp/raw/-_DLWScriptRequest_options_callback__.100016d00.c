// -[DLWScriptRequest options:callback:] @ 0x100016d00
void __cdecl -[DLWScriptRequest options:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("OPTIONS"), a3, a4);
}
