// -[DLWRewriteRuleParser parseMapLocalWithString:] @ 0x1001d4d5c
id __cdecl -[DLWRewriteRuleParser parseMapLocalWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *regexString; // x8
  __int64 v6; // x1
  void *v7; // x20
  id v8; // x19

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v4 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
  regexString = self->_regexString;
  self->_regexString = v4;
  objc_release(regexString);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___DLWMapLocalAction, v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser mapLocalDictionary](self, "mapLocalDictionary"));
  objc_msgSend(v7, "setValuesForKeysWithDictionary:", v8);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v7);
}
