// -[DLWRewriteRuleParser parseString:limit:] @ 0x1001d44a8
id __cdecl -[DLWRewriteRuleParser parseString:limit:](DLWRewriteRuleParser *self, SEL a2, id a3, unsigned __int64 a4)
{
  __int64 v6; // x1
  void *v7; // x21
  char *v8; // x23
  id v9; // x0
  void *v10; // x22

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
  do
  {
    v8 = (char *)objc_msgSend(v7, "count") + 1;
    if ( v8 == (char *)a4 )
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
    else
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
    v10 = v9;
    if ( !v9 )
      break;
    objc_msgSend(v7, "addObject:", v9);
    objc_release(v10);
  }
  while ( v8 != (char *)a4 );
  return objc_autoreleaseReturnValue(v7);
}
