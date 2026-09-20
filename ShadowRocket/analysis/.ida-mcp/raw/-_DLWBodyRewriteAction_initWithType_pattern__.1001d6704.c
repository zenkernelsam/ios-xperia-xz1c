// -[DLWBodyRewriteAction initWithType:pattern:] @ 0x1001d6704
DLWBodyRewriteAction *__cdecl -[DLWBodyRewriteAction initWithType:pattern:](
        DLWBodyRewriteAction *self,
        SEL a2,
        signed __int64 a3,
        id a4)
{
  id v6; // x19
  DLWBodyRewriteAction *v7; // x0
  DLWBodyRewriteAction *v8; // x20
  __int64 v9; // x1
  __int64 v10; // x0
  NSMutableArray *replaces; // x8
  DLWRewriteRuleParser *v12; // x21
  id v13; // x0
  id v14; // x22
  id v15; // x24
  void *v16; // x27
  id v17; // x0
  __int64 v18; // x1
  void *v19; // x25
  __int64 v20; // x26
  NSRegularExpression *v21; // x28
  void *v22; // x0
  DLWLogger *v23; // x27
  void *v24; // x28
  DLWJQManager *v25; // x0
  DLWJQManager *jqManager; // x8
  DLWBodyRewriteAction *v27; // x21
  void *v28; // x22
  id v30; // [xsp+8h] [xbp-68h] BYREF
  objc_super v31; // [xsp+10h] [xbp-60h] BYREF

  v6 = objc_retain(a4);
  v31.receiver = self;
  v31.super_class = (Class)&OBJC_CLASS___DLWBodyRewriteAction;
  v7 = -[DLWHTTPRewriteAction initWithType:](&v31, "initWithType:", a3);
  v8 = v7;
  if ( !v7 )
    goto LABEL_18;
  -[DLWBodyRewriteAction setPattern:](v7, "setPattern:", v6);
  -[DLWHTTPRewriteAction setActionType:](v8, "setActionType:", 1);
  if ( (unsigned __int64)(a3 - 3) < 2 )
  {
    v25 = -[DLWJQManager initWithPattern:](objc_alloc(&OBJC_CLASS___DLWJQManager), "initWithPattern:", v6);
    jqManager = v8->_jqManager;
    v8->_jqManager = v25;
    objc_release(jqManager);
    if ( !v8->_jqManager )
      goto LABEL_14;
LABEL_18:
    v27 = objc_retain(v8);
    goto LABEL_19;
  }
  if ( (unsigned __int64)(a3 - 1) > 1 )
    goto LABEL_18;
  v10 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v9);
  replaces = v8->_replaces;
  v8->_replaces = (NSMutableArray *)v10;
  objc_release(replaces);
  v12 = -[DLWRewriteRuleParser initWithString:](objc_alloc(&OBJC_CLASS___DLWRewriteRuleParser), "initWithString:", v6);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](v12, "nextToken"));
  if ( v13 )
  {
    v14 = v13;
    v15 = 0;
    while ( 1 )
    {
      v16 = v15;
      v17 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](v12, "nextToken"));
      if ( !v17 )
        break;
      v19 = v17;
      v20 = objc_opt_new(&OBJC_CLASS___DLWBodyRewriteActionReplace, v18);
      v30 = v15;
      v21 = objc_retainAutoreleasedReturnValue(
              +[NSRegularExpression regularExpressionWithPattern:options:error:](
                &OBJC_CLASS___NSRegularExpression,
                "regularExpressionWithPattern:options:error:",
                v14,
                1,
                &v30));
      v15 = objc_retain(v30);
      objc_release(v16);
      v22 = *(void **)(v20 + 8);
      *(_QWORD *)(v20 + 8) = v21;
      objc_release(v22);
      if ( v15 )
      {
        if ( byte_100804E10 == 1 )
        {
          v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "localizedDescription"));
          -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("Error creating regex: %@"), v24);
          objc_release(v24);
          objc_release(v23);
        }
      }
      else
      {
        objc_storeStrong((id *)(v20 + 16), v19);
        -[NSMutableArray addObject:](v8->_replaces, "addObject:", v20);
      }
      objc_release((id)v20);
      objc_release(v19);
      objc_release(v14);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](v12, "nextToken"));
      if ( !v14 )
        goto LABEL_17;
    }
    objc_release(v14);
  }
  else
  {
    v15 = 0;
  }
LABEL_17:
  v28 = -[NSMutableArray count](v8->_replaces, "count");
  objc_release(v15);
  objc_release(v12);
  if ( v28 )
    goto LABEL_18;
LABEL_14:
  v27 = 0;
LABEL_19:
  objc_release(v6);
  objc_release(v8);
  return v27;
}
