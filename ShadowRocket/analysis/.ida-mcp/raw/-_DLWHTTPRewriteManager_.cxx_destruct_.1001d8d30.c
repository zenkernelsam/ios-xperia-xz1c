// -[DLWHTTPRewriteManager .cxx_destruct] @ 0x1001d8d30
void __cdecl -[DLWHTTPRewriteManager .cxx_destruct](DLWHTTPRewriteManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_parser, 0);
  objc_storeStrong((id *)&self->_ruleMap, 0);
  objc_storeStrong((id *)&self->_parsedRules, 0);
}
