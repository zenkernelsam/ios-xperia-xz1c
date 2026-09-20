// -[DLWRewriteRuleParser parseWithHeaderString:] @ 0x1001d46e0
id __cdecl -[DLWRewriteRuleParser parseWithHeaderString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  __int64 v4; // x1
  void *v5; // x20
  void *v6; // x21
  id v7; // x0
  void *v8; // x22

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v4);
  do
  {
    v6 = objc_msgSend(v5, "count");
    if ( v6 == (void *)3 )
      v7 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
    else
      v7 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
    v8 = v7;
    if ( !v7 )
      break;
    objc_msgSend(v5, "addObject:", v7);
    objc_release(v8);
  }
  while ( v6 != (void *)3 );
  return objc_autoreleaseReturnValue(v5);
}
