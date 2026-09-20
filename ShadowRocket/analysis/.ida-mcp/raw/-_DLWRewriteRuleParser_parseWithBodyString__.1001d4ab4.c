// -[DLWRewriteRuleParser parseWithBodyString:] @ 0x1001d4ab4
id __cdecl -[DLWRewriteRuleParser parseWithBodyString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x0
  NSString *v6; // x8
  id v7; // x0
  void *v8; // x21
  NSString *regexString; // x8
  NSArray *v10; // x20
  _QWORD v12[3]; // [xsp+0h] [xbp-40h] BYREF

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
  if ( (char *)-[DLWRewriteRuleParser requestTypeWithString:](self, "requestTypeWithString:", v4) - 1 <= (char *)3
    && (v5 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken")),
        v6 = self->_regexString,
        self->_regexString = v5,
        objc_release(v6),
        (v7 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"))) != 0) )
  {
    v8 = v7;
    regexString = self->_regexString;
    v12[0] = v4;
    v12[1] = regexString;
    v12[2] = v7;
    v10 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v12, 3));
    objc_release(v8);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
