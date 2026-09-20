// -[DLWHTTPParserContext .cxx_destruct] @ 0x10001ad70
void __cdecl -[DLWHTTPParserContext .cxx_destruct](DLWHTTPParserContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_modifications, 0);
  objc_storeStrong((id *)&self->_originalData, 0);
}
