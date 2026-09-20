// -[DLWRewriteRuleParser mapLocalDictionary] @ 0x1001d4dd8
id __cdecl -[DLWRewriteRuleParser mapLocalDictionary](DLWRewriteRuleParser *self, SEL a2)
{
  void *v3; // x19
  id v4; // x0
  id v5; // x21
  id v6; // x0
  void *v7; // x22
  void *v8; // x23
  void *v9; // x21

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextKey](self, "nextKey"));
  if ( v4 )
  {
    v5 = v4;
    while ( 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
      if ( !v6 )
        break;
      v7 = v6;
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dlw_trim"));
      objc_release(v5);
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "dlw_trim"));
      objc_release(v7);
      objc_msgSend(v3, "setObject:forKeyedSubscript:", v9, v8);
      objc_release(v9);
      objc_release(v8);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextKey](self, "nextKey"));
      if ( !v5 )
        return objc_autoreleaseReturnValue(v3);
    }
    objc_release(v5);
  }
  return objc_autoreleaseReturnValue(v3);
}
