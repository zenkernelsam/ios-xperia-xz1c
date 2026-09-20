// -[DLWRewriteRuleParser parseHeaderWithString:] @ 0x1001d4778
id __cdecl -[DLWRewriteRuleParser parseHeaderWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x19
  signed __int64 v5; // x0
  __int64 v6; // x24
  NSString *v7; // x0
  NSString *regexString; // x8
  DLWHeaderRewriteAction *v9; // x25
  id v10; // x20
  __int64 v11; // x0
  __int64 v12; // x25
  id v13; // x21
  void *v14; // x22
  id v15; // x23
  id v16; // x0
  NSRegularExpression *v17; // x26
  id v18; // x27
  id v19; // x0
  DLWLogger *v20; // x24
  void *v21; // x25
  id v23; // [xsp+8h] [xbp-58h] BYREF

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
  if ( v4 )
  {
    v5 = -[DLWRewriteRuleParser requestTypeWithString:](self, "requestTypeWithString:", v4);
    v6 = v5;
    if ( (unsigned __int64)(v5 - 1) >= 2 )
    {
      if ( v5 )
      {
LABEL_13:
        v10 = 0;
        v13 = 0;
        goto LABEL_14;
      }
      objc_storeStrong((id *)&self->_regexString, v4);
      v6 = 1;
    }
    else
    {
      v7 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
      regexString = self->_regexString;
      self->_regexString = v7;
      objc_release(regexString);
      if ( !self->_regexString )
        goto LABEL_13;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
    v11 = -[DLWRewriteRuleParser behaviorWithString:](self, "behaviorWithString:", v10);
    v12 = v11;
    v13 = 0;
    if ( v11 > 2 )
    {
      if ( v11 != 3 )
      {
        if ( v11 == 4 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
          v15 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
          v16 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
          v14 = v16;
          v9 = 0;
          if ( v13 && v15 && v16 )
          {
            v23 = 0;
            v17 = objc_retainAutoreleasedReturnValue(
                    +[NSRegularExpression regularExpressionWithPattern:options:error:](
                      &OBJC_CLASS___NSRegularExpression,
                      "regularExpressionWithPattern:options:error:",
                      v15,
                      1,
                      &v23));
            v18 = objc_retain(v23);
            if ( v17 )
            {
              v9 = -[DLWHeaderRewriteAction initWithType:behavior:name:value:replaceRegex:](
                     objc_alloc(&OBJC_CLASS___DLWHeaderRewriteAction),
                     "initWithType:behavior:name:value:replaceRegex:",
                     v6,
                     4,
                     v13,
                     v14,
                     v17);
            }
            else
            {
              if ( byte_100804E10 == 1 )
              {
                v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "localizedDescription"));
                -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("Error creating regex: %@"), v21);
                objc_release(v21);
                objc_release(v20);
              }
              v9 = 0;
            }
            objc_release(v17);
            objc_release(v18);
          }
          goto LABEL_32;
        }
        goto LABEL_26;
      }
    }
    else if ( v11 != 1 )
    {
      if ( v11 == 2 )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
        if ( !v13 )
        {
LABEL_14:
          v14 = 0;
          v15 = 0;
          v9 = 0;
LABEL_32:
          objc_release(v15);
          objc_release(v14);
          objc_release(v13);
          objc_release(v10);
          goto LABEL_33;
        }
        v9 = -[DLWHeaderRewriteAction initWithType:behavior:name:](
               objc_alloc(&OBJC_CLASS___DLWHeaderRewriteAction),
               "initWithType:behavior:name:",
               v6,
               2,
               v13);
        v14 = 0;
LABEL_25:
        v15 = 0;
        goto LABEL_32;
      }
LABEL_26:
      v14 = 0;
      v15 = 0;
      v9 = 0;
      goto LABEL_32;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
    v14 = v19;
    v15 = 0;
    if ( !v13 || !v19 )
    {
      v9 = 0;
      goto LABEL_32;
    }
    v9 = -[DLWHeaderRewriteAction initWithType:behavior:name:value:](
           objc_alloc(&OBJC_CLASS___DLWHeaderRewriteAction),
           "initWithType:behavior:name:value:",
           v6,
           v12,
           v13,
           v19);
    goto LABEL_25;
  }
  v9 = 0;
LABEL_33:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
