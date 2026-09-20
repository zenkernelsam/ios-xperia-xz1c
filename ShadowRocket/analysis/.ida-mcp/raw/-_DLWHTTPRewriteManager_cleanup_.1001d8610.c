// -[DLWHTTPRewriteManager cleanup] @ 0x1001d8610
void __cdecl -[DLWHTTPRewriteManager cleanup](DLWHTTPRewriteManager *self, SEL a2)
{
  NSMutableDictionary *ruleMap; // x0
  DLWRewriteRuleParser *parser; // x0

  ruleMap = self->_ruleMap;
  self->_ruleMap = 0;
  objc_release(ruleMap);
  parser = self->_parser;
  self->_parser = 0;
  objc_release(parser);
}
