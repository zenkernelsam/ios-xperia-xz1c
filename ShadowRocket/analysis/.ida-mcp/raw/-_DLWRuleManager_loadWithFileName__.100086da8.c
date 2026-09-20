// -[DLWRuleManager loadWithFileName:] @ 0x100086da8
void __cdecl -[DLWRuleManager loadWithFileName:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  FMDatabase *v6; // x21
  NSObject *v7; // x22
  FMDatabase *v8; // x21
  NSString *v9; // x23
  FMDatabase *v10; // x22
  FMDatabase *v11; // x22
  FMDatabase *v12; // x22
  id v13; // x0
  FMDatabase *v14; // x22
  id v15; // x0
  FMDatabase *v16; // x23
  id v17; // x22
  FMDatabase *v18; // x24
  id v19; // x23
  void **block; // [xsp+8h] [xbp-58h] BYREF
  __int64 v21; // [xsp+10h] [xbp-50h]
  __int64 (__fastcall *v22)(); // [xsp+18h] [xbp-48h]
  void *v23; // [xsp+20h] [xbp-40h]
  id v24; // [xsp+28h] [xbp-38h]

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("rule manager load rule file => %@"), v4);
    objc_release(v5);
  }
  -[DLWRuleManager setFileName:](self, "setFileName:", v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v7 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
  block = _NSConcreteStackBlock;
  v21 = 3254779904LL;
  v22 = sub_100087084;
  v23 = &unk_100718448;
  v8 = objc_retain(v6);
  v24 = v8;
  dispatch_async(v7, &block);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager path](self, "path"));
  v10 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v9));
  -[DLWRuleManager setDb:](self, "setDb:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  -[FMDatabase openWithFlags:](v11, "openWithFlags:", 1);
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v13 = objc_unsafeClaimAutoreleasedReturnValue(-[FMDatabase executeQuery:](v12, "executeQuery:", CFSTR("pragma journal_mode = OFF")));
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v15 = objc_unsafeClaimAutoreleasedReturnValue(-[FMDatabase executeQuery:](v14, "executeQuery:", CFSTR("pragma synchronous = OFF")));
  objc_release(v14);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v17 = objc_retainAutoreleasedReturnValue(
          -[FMDatabase executeQuery:](
            v16,
            "executeQuery:",
            CFSTR("select count(*) as c from rule where name=?"),
            v4,
            block,
            v21,
            v22,
            v23));
  objc_release(v16);
  if ( (unsigned int)objc_msgSend(v17, "next") && !(unsigned int)objc_msgSend(v17, "intForColumnIndex:", 0) )
    -[DLWRuleManager setFileName:](self, "setFileName:", CFSTR("default.db"));
  objc_msgSend(v17, "close");
  v18 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](self, "db"));
  v19 = objc_retainAutoreleasedReturnValue(
          -[FMDatabase executeQuery:](
            v18,
            "executeQuery:",
            CFSTR("SELECT count(*) FROM sqlite_master WHERE type='table' AND name='ipcidr'")));
  objc_release(v17);
  objc_release(v18);
  if ( (unsigned int)objc_msgSend(v19, "next") )
    -[DLWRuleManager setHasIPCIDRTable:](
      self,
      "setHasIPCIDRTable:",
      (unsigned int)objc_msgSend(v19, "intForColumnIndex:", 0) != 0);
  objc_msgSend(v19, "close");
  objc_release(v19);
  objc_release(v24);
  objc_release(v8);
  objc_release(v4);
}
