// -[DLWScriptStream httpParser] @ 0x100117938
DLWHTTPParser *__cdecl -[DLWScriptStream httpParser](DLWScriptStream *self, SEL a2)
{
  DLWHTTPParser *httpParser; // x0
  DLWHTTPParser *v4; // x0
  DLWHTTPParser *v5; // x8

  httpParser = self->_httpParser;
  if ( !httpParser )
  {
    v4 = -[DLWHTTPParser initWithStream:](objc_alloc(&OBJC_CLASS___DLWHTTPParser), "initWithStream:", self);
    v5 = self->_httpParser;
    self->_httpParser = v4;
    objc_release(v5);
    httpParser = self->_httpParser;
  }
  return objc_retainAutoreleaseReturnValue(httpParser);
}
