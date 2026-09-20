// -[DLWRewriteRuleParser initWithString:] @ 0x1001d3cd8
DLWRewriteRuleParser *__cdecl -[DLWRewriteRuleParser initWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x19
  DLWRewriteRuleParser *v5; // x20
  const __CFString *v6; // x0
  NSString *string; // x8
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWRewriteRuleParser;
  v5 = -[DLWRewriteRuleParser init](&v9, "init");
  if ( v5 )
  {
    if ( v4 )
      v6 = (const __CFString *)objc_msgSend(v4, "copy");
    else
      v6 = &stru_100735290;
    string = v5->_string;
    v5->_string = &v6->isa;
    objc_release(string);
    v5->_currentIndex = 0;
    v5->_isEscaped = 0;
  }
  objc_release(v4);
  return v5;
}
