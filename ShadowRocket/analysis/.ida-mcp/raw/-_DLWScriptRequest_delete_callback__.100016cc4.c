// -[DLWScriptRequest delete:callback:] @ 0x100016cc4
void __cdecl -[DLWScriptRequest delete:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4)
{
  -[DLWScriptRequest request:urlOrOptions:callback:](self, "request:urlOrOptions:callback:", CFSTR("DELETE"), a3, a4);
}
