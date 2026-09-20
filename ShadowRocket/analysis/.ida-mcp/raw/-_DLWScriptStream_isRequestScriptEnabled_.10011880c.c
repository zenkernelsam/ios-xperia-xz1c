// -[DLWScriptStream isRequestScriptEnabled] @ 0x10011880c
bool __cdecl -[DLWScriptStream isRequestScriptEnabled](DLWScriptStream *self, SEL a2)
{
  if ( self->_requestScript )
    return 1;
  else
    return -[DLWHTTPRewriteSet isRequestEnabled](self->_httpRewriteSet, "isRequestEnabled");
}
