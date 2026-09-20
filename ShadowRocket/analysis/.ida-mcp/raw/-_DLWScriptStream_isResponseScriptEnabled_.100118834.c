// -[DLWScriptStream isResponseScriptEnabled] @ 0x100118834
bool __cdecl -[DLWScriptStream isResponseScriptEnabled](DLWScriptStream *self, SEL a2)
{
  if ( self->_responseScript )
    return 1;
  else
    return -[DLWHTTPRewriteSet isResponseEnabled](self->_httpRewriteSet, "isResponseEnabled");
}
