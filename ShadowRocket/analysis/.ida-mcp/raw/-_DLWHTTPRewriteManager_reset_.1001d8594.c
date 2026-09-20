// -[DLWHTTPRewriteManager reset] @ 0x1001d8594
void __cdecl -[DLWHTTPRewriteManager reset](DLWHTTPRewriteManager *self, SEL a2)
{
  NSMutableArray *v3; // x0
  NSMutableArray *parsedRules; // x8
  NSMutableDictionary *v5; // x0
  NSMutableDictionary *ruleMap; // x8
  __int64 v7; // x1
  DLWRewriteRuleParser *v8; // x0
  DLWRewriteRuleParser *parser; // x8

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  parsedRules = self->_parsedRules;
  self->_parsedRules = v3;
  objc_release(parsedRules);
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  ruleMap = self->_ruleMap;
  self->_ruleMap = v5;
  objc_release(ruleMap);
  v8 = (DLWRewriteRuleParser *)objc_opt_new(&OBJC_CLASS___DLWRewriteRuleParser, v7);
  parser = self->_parser;
  self->_parser = v8;
  objc_release(parser);
}
