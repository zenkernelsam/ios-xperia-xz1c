// -[DLWRuleManager lookupAddrressWithDomain:] @ 0x100091da4
id __cdecl -[DLWRuleManager lookupAddrressWithDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDomainTrie *v5; // x20
  DLWHostRecord *v6; // x23
  void *v7; // x0
  id v8; // x22
  void *v9; // x24
  __int64 v10; // x20
  void *v11; // x24
  void *v12; // x27
  NSNumber *v13; // x28
  NSArray *v14; // x26
  id v15; // x27
  signed __int64 v16; // x26
  void *v17; // x0
  void *v18; // x27
  void *v19; // x24
  void *v20; // x25
  NSString *v22; // [xsp+8h] [xbp-78h]
  FMDatabase *v23; // [xsp+10h] [xbp-70h]
  _QWORD v24[2]; // [xsp+18h] [xbp-68h] BYREF

  v4 = objc_retain(a3);
  if ( !-[DLWRuleManager hostCount](self, "hostCount") )
  {
    v6 = 0;
    goto LABEL_25;
  }
  if ( -[DLWRuleManager hostCount](self, "hostCount") <= 1023 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager hostTrie](self, "hostTrie"));
    v6 = (DLWHostRecord *)objc_retainAutoreleasedReturnValue(-[DLWDomainTrie searchDomain:](v5, "searchDomain:", v4));
    v7 = v5;
    goto LABEL_24;
  }
  v23 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v8 = objc_retain(v4);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
  v9 = objc_msgSend(v8, "length");
  if ( v9 < (void *)-[DLWRuleManager minHostLength](self, "minHostLength") )
  {
    v6 = 0;
    goto LABEL_23;
  }
  v10 = 1;
  while ( 1 )
  {
    v11 = objc_autoreleasePoolPush();
    v12 = objc_msgSend(v8, "length");
    if ( v12 > (void *)-[DLWRuleManager maxHostLength](self, "maxHostLength") )
      goto LABEL_12;
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInteger:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInteger:",
              -[NSString hash](v22, "hash")));
    v24[0] = v13;
    v24[1] = v8;
    v14 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v24, 2));
    v15 = objc_retainAutoreleasedReturnValue(
            -[FMDatabase executeQuery:withArgumentsInArray:](
              v23,
              "executeQuery:withArgumentsInArray:",
              CFSTR("select value, type from host where name = ? and host = ? ORDER BY name, host DESC limit 1"),
              v14));
    objc_release(v14);
    objc_release(v13);
    if ( (unsigned int)objc_msgSend(v15, "next") )
      break;
    v16 = -[DLWRuleManager wildcardCount](self, "wildcardCount");
    objc_msgSend(v15, "close");
    if ( !v16 )
    {
      v6 = 0;
      goto LABEL_21;
    }
    objc_release(v15);
LABEL_12:
    v17 = objc_msgSend(v8, "rangeOfString:options:range:", CFSTR("."), 0, 1, (char *)objc_msgSend(v8, "length") - 1);
    if ( v17 == (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      v6 = 0;
      goto LABEL_22;
    }
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringFromIndex:", v17));
    objc_release(v8);
    objc_autoreleasePoolPop(v11);
    v19 = objc_msgSend(v18, "length");
    --v10;
    v8 = v18;
    if ( v19 < (void *)-[DLWRuleManager minHostLength](self, "minHostLength") )
    {
      v6 = 0;
      v8 = v18;
      goto LABEL_23;
    }
  }
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "stringForColumnIndex:", 0));
  v6 = -[DLWHostRecord initWithValue:type:](
         objc_alloc(&OBJC_CLASS___DLWHostRecord),
         "initWithValue:type:",
         v20,
         (unsigned __int8)objc_msgSend(v15, "intForColumnIndex:", 1));
  objc_msgSend(v15, "close");
  if ( -[DLWHostRecord isStar](v6, "isStar") && v10 )
  {
    objc_release(v6);
    v6 = 0;
  }
  objc_release(v20);
LABEL_21:
  objc_release(v15);
LABEL_22:
  objc_autoreleasePoolPop(v11);
LABEL_23:
  objc_release(v22);
  objc_release(v8);
  v7 = v23;
LABEL_24:
  objc_release(v7);
LABEL_25:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
