// -[DLWScriptStream hasHopRequest] @ 0x10011ae00
bool __cdecl -[DLWScriptStream hasHopRequest](DLWScriptStream *self, SEL a2)
{
  DLWHTTPParser *httpParser; // x0

  httpParser = self->_httpParser;
  if ( httpParser )
    LOBYTE(httpParser) = -[DLWHTTPParser hasHopRequest](httpParser, "hasHopRequest");
  return (char)httpParser;
}
