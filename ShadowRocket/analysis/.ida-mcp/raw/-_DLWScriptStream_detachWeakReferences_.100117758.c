// -[DLWScriptStream detachWeakReferences] @ 0x100117758
void __cdecl -[DLWScriptStream detachWeakReferences](DLWScriptStream *self, SEL a2)
{
  -[DLWHTTPParser setStream:](self->_httpParser, "setStream:", 0);
}
