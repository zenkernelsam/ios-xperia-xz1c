// -[DLWGroupTester _startTestStream] @ 0x100165f5c
void __cdecl -[DLWGroupTester _startTestStream](DLWGroupTester *self, SEL a2)
{
  DLWGroupTester *v2; // x19
  NSMutableArray *v3; // x20
  NSMutableDictionary *v4; // x21
  void *v5; // x22
  DLWLogger *v6; // x20
  id v7; // x19
  unsigned __int64 v8; // x20
  unsigned __int64 v9; // x21
  NSArray *v10; // x22
  void *v11; // x24
  id v12; // x22
  void *v13; // x23
  void *v14; // x0
  DLWLogger *v15; // x22
  id v16; // x19
  __int64 v17; // x1
  void *v18; // x22
  NSMutableArray *v19; // x24
  void *v20; // x19
  void *v21; // x0
  void *v22; // x24
  __int64 v23; // x21
  void *i; // x20
  __int64 v25; // x25
  DLWRuleManager *v26; // x26
  NSArray *v27; // x27
  id v28; // x28
  id v29; // x26
  void *v30; // x27
  NSArray *v31; // x22
  DLWRuleManager *v32; // x22
  id v33; // x25
  id v34; // x22
  id v35; // x24
  NSMutableDictionary *v36; // x23
  NSMutableDictionary *v37; // x23
  void *v38; // x23
  DLWLogger *v39; // x23
  id v40; // x24
  NSMutableArray *v41; // x23
  void *v42; // x24
  NSString *v43; // x25
  DLWPolicyGroup *v44; // [xsp+10h] [xbp-150h]
  DLWGroupTester *v45; // [xsp+20h] [xbp-140h]
  __int128 v46; // [xsp+30h] [xbp-130h] BYREF
  __int128 v47; // [xsp+40h] [xbp-120h]
  __int128 v48; // [xsp+50h] [xbp-110h]
  __int128 v49; // [xsp+60h] [xbp-100h]
  __int64 v50; // [xsp+78h] [xbp-E8h] BYREF
  _BYTE v51[128]; // [xsp+80h] [xbp-E0h] BYREF

  v2 = self;
  if ( ((unsigned __int8)-[DLWGroupTester flags](self, "flags") & 5) == 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](v2, "servers"));
    if ( -[NSMutableArray count](v3, "count") )
    {
      objc_release(v3);
      goto LABEL_5;
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](v2, "streams"));
    v5 = -[NSMutableDictionary count](v4, "count");
    objc_release(v4);
    objc_release(v3);
    if ( v5 )
    {
LABEL_5:
      if ( byte_100804E10 == 1 )
      {
        v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
        -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("group tester <%@> is working"), v7);
        objc_release(v7);
        objc_release(v6);
      }
      return;
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](v2, "group"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](v2, "policyGroup"));
    if ( !(v8 | v9) )
    {
      if ( byte_100804E10 != 1 )
      {
LABEL_36:
        objc_release((id)v9);
        objc_release((id)v8);
        return;
      }
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
      -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("group tester <%@> no group available"), v16);
      objc_release(v16);
LABEL_35:
      objc_release(v15);
      goto LABEL_36;
    }
    -[DLWGroupTester setFallbackTestContext:](v2, "setFallbackTestContext:", 0);
    if ( v8 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)v8, "items"));
      v11 = -[NSArray copy](v10, "copy");
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "serversWithIds:", v11));
      v14 = v12;
    }
    else
    {
      if ( (unsigned int)objc_msgSend((id)v9, "isFallback") )
      {
        v44 = (DLWPolicyGroup *)v9;
        v18 = (void *)objc_opt_new(&OBJC_CLASS___DLWFallbackTestContext, v17);
        v46 = 0u;
        v47 = 0u;
        v48 = 0u;
        v49 = 0u;
        v45 = v2;
        v19 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](v2, "items"));
        v20 = -[NSMutableArray copy](v19, "copy");
        objc_release(v19);
        v21 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
        if ( v21 )
        {
          v22 = v21;
          v23 = *(_QWORD *)v47;
          do
          {
            for ( i = 0; i != v22; i = (char *)i + 1 )
            {
              if ( *(_QWORD *)v47 != v23 )
                objc_enumerationMutation(v20);
              v25 = *(_QWORD *)(*((_QWORD *)&v46 + 1) + 8LL * (_QWORD)i);
              v26 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
              v50 = v25;
              v27 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v50, 1));
              v28 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGroupPolicies:](v26, "lookupGroupPolicies:", v27));
              objc_release(v27);
              objc_release(v26);
              v29 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
              v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "serversWithNames:", v28));
              objc_release(v29);
              objc_msgSend(v18, "addServers:forItem:", v30, v25);
              objc_release(v30);
              objc_release(v28);
            }
            v22 = objc_msgSend(v20, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
          }
          while ( v22 );
        }
        objc_release(v20);
        v2 = v45;
        -[DLWGroupTester setFallbackTestContext:](v45, "setFallbackTestContext:", v18);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "servers"));
        objc_release(v18);
        v9 = (unsigned __int64)v44;
        v8 = 0;
        goto LABEL_23;
      }
      v31 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)v9, "items"));
      v11 = -[NSArray copy](v31, "copy");
      objc_release(v31);
      v32 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v33 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGroupPolicies:](v32, "lookupGroupPolicies:", v11));
      objc_release(v32);
      v34 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "serversWithNames:", v33));
      objc_release(v34);
      v14 = v33;
    }
    objc_release(v14);
    objc_release(v11);
LABEL_23:
    v35 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester currentKey](v2, "currentKey"));
    v15 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                         -[DLWGroupTester _serversByPrioritizingKey:servers:](
                           v2,
                           "_serversByPrioritizingKey:servers:",
                           v35,
                           v13));
    objc_release(v13);
    objc_release(v35);
    if ( -[DLWLogger count](v15, "count") )
    {
      -[DLWGroupTester setCurrentMinTime:](v2, "setCurrentMinTime:", 0.0);
      -[DLWGroupTester setCurrentParallelCount:](
        v2,
        "setCurrentParallelCount:",
        -[DLWGroupTester _parallelCountForServerCount:](
          v2,
          "_parallelCountForServerCount:",
          -[DLWLogger count](v15, "count")));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](v2, "streams"));
      objc_release(v36);
      if ( !v36 )
      {
        v37 = objc_retainAutoreleasedReturnValue(
                +[NSMutableDictionary dictionaryWithCapacity:](
                  &OBJC_CLASS___NSMutableDictionary,
                  "dictionaryWithCapacity:",
                  -[DLWGroupTester currentParallelCount](v2, "currentParallelCount")));
        -[DLWGroupTester setStreams:](v2, "setStreams:", v37);
        objc_release(v37);
      }
      v38 = -[DLWLogger mutableCopy](v15, "mutableCopy");
      -[DLWGroupTester setServers:](v2, "setServers:", v38);
      objc_release(v38);
      -[DLWGroupTester _doNextTesting](v2, "_doNextTesting");
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v39 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v40 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](v2, "logDescription"));
        -[DLWLogger log:format:](v39, "log:format:", 3, CFSTR("group tester <%@> no server to test"), v40);
        objc_release(v40);
        objc_release(v39);
      }
      if ( (unsigned int)objc_msgSend((id)v9, "isFallback") )
      {
        -[DLWGroupTester setLastServerId:](v2, "setLastServerId:", 0);
        v41 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](v2, "items"));
        v42 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v41, "firstObject"));
        if ( v42 )
        {
          -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v42);
        }
        else
        {
          v43 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](v2, "lastPolicy"));
          -[DLWGroupTester setLastPolicy:](v2, "setLastPolicy:", v43);
          objc_release(v43);
        }
        objc_release(v42);
        objc_release(v41);
        -[DLWGroupTester setFallbackTestContext:](v2, "setFallbackTestContext:", 0);
      }
      -[DLWGroupTester setFlags:](v2, "setFlags:", (unsigned int)-[DLWGroupTester flags](v2, "flags") | 4);
    }
    goto LABEL_35;
  }
}
