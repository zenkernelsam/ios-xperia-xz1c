// -[DLWHTTPRewriteRule .cxx_destruct] @ 0x1001d8508
void __cdecl -[DLWHTTPRewriteRule .cxx_destruct](DLWHTTPRewriteRule *self, SEL a2)
{
  objc_storeStrong((id *)&self->_responseActions, 0);
  objc_storeStrong((id *)&self->_requestActions, 0);
  objc_storeStrong((id *)&self->_regex, 0);
}
