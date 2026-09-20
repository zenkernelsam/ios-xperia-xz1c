// -[DLWRewriteRuleParser parseBodyWithString:] @ 0x1001d4bbc
id __cdecl -[DLWRewriteRuleParser parseBodyWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x19
  signed __int64 v5; // x0
  signed __int64 v6; // x21
  NSString *v7; // x0
  NSString *regexString; // x8
  id v9; // x20
  DLWBodyRewriteAction *v10; // x21

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
  v5 = -[DLWRewriteRuleParser requestTypeWithString:](self, "requestTypeWithString:", v4);
  if ( (unsigned __int64)(v5 - 1) <= 3
    && (v6 = v5,
        v7 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken")),
        regexString = self->_regexString,
        self->_regexString = v7,
        objc_release(regexString),
        self->_regexString) )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
    if ( v9 )
      v10 = -[DLWBodyRewriteAction initWithType:pattern:](
              objc_alloc(&OBJC_CLASS___DLWBodyRewriteAction),
              "initWithType:pattern:",
              v6,
              v9);
    else
      v10 = 0;
    objc_release(v9);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
