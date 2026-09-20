// -[DLWRuleManager init] @ 0x100086bb0
DLWRuleManager *__cdecl -[DLWRuleManager init](DLWRuleManager *self, SEL a2)
{
  DLWRuleManager *v2; // x0
  __int64 v3; // x1
  DLWRuleManager *v4; // x19
  id v5; // x20
  DLWTrieRule *v6; // x21
  void *v7; // x21
  void *v8; // x22
  dispatch_semaphore_t v9; // x21
  __int64 v10; // x1
  void *v11; // x21
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWRuleManager;
  v2 = -[DLWRuleManager init](&v13, "init");
  v4 = v2;
  if ( v2 )
  {
    v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v2, v3));
    v6 = objc_alloc_init(&OBJC_CLASS___DLWTrieRule);
    -[DLWRuleManager setTrieRule:](v4, "setTrieRule:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "path"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "stringByAppendingPathComponent:", CFSTR("rule.db")));
    -[DLWRuleManager setPath:](v4, "setPath:", v8);
    objc_release(v8);
    objc_release(v7);
    v9 = dispatch_semaphore_create(1);
    -[DLWRuleManager setLock:](v4, "setLock:", v9);
    objc_release(v9);
    v11 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v10);
    -[DLWRuleManager setState:](v4, "setState:", v11);
    objc_release(v11);
    objc_release(v5);
  }
  return v4;
}
