// -[DLWScriptRequest head:callback:] @ 0x100016cec
void __cdecl -[DLWScriptRequest head:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("HEAD"), a3, a4);
}
