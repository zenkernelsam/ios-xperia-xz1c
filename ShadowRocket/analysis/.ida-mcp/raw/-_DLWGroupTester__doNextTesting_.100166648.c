// -[DLWGroupTester _doNextTesting] @ 0x100166648
void __cdecl -[DLWGroupTester _doNextTesting](DLWGroupTester *self, SEL a2)
{
  DLWGroup *v3; // x20
  DLWPolicyGroup *v4; // x0
  DLWPolicyGroup *v5; // x27
  NSURL *v6; // x0
  NSURL *v7; // x22
  NSString *v8; // x23
  DLWGroup *v9; // x0
  DLWRuleManager *v10; // x24
  NSString *v11; // x23
  NSURL *v12; // x24
  NSString *v13; // x24
  DLWGroupManager *v14; // x24
  NSURL *v15; // x25
  int v16; // w25
  unsigned __int64 v17; // x23
  NSMutableArray *v18; // x24
  char *v19; // x23
  NSMutableDictionary *v20; // x26
  NSMutableDictionary *v21; // x24
  NSMutableDictionary *v22; // x26
  unsigned __int64 v23; // x19
  NSMutableArray *v24; // x23
  char *v25; // x24
  char *v26; // x23
  char *i; // x24
  NSMutableArray *v28; // x27
  void *v29; // x26
  DLWLogger *v30; // x27
  id v31; // x28
  void *v32; // x20
  DLWTestStream *v33; // x20
  OS_dispatch_queue *v34; // x27
  DLWTestStream *v35; // x20
  NSMutableDictionary *v36; // x27
  NSNumber *v37; // x28
  NSMutableArray *v38; // x21
  DLWPolicyGroup *v39; // [xsp+20h] [xbp-70h]
  DLWGroup *v40; // [xsp+28h] [xbp-68h]

  if ( (-[DLWGroupTester flags](self, "flags") & 1) != 0 )
    return;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  v5 = v4;
  if ( v3 )
    v4 = (DLWPolicyGroup *)v3;
  v6 = (NSURL *)objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup URL](v4, "URL"));
  v7 = v6;
  if ( !v6 || (v8 = objc_retainAutoreleasedReturnValue(-[NSURL host](v6, "host")), objc_release(v8), !v8) )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxyTestUrl](v10, "proxyTestUrl"));
    objc_release(v10);
    if ( -[NSString length](v11, "length") )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v11));
      objc_release(v7);
      v7 = v12;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[NSURL host](v7, "host"));
    objc_release(v13);
    if ( !v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
      v15 = (NSURL *)objc_retainAutoreleasedReturnValue(-[DLWGroupManager URL](v14, "URL"));
      objc_release(v7);
      objc_release(v14);
      v7 = v15;
    }
    objc_release(v11);
    if ( v3 )
      goto LABEL_8;
LABEL_14:
    v9 = (DLWGroup *)v5;
    goto LABEL_15;
  }
  if ( !v3 )
    goto LABEL_14;
LABEL_8:
  v9 = v3;
LABEL_15:
  v16 = -[DLWGroup timeout](v9, "timeout");
  v17 = -[DLWGroupTester currentParallelCount](self, "currentParallelCount");
  if ( !v17 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
    v19 = (char *)-[NSMutableArray count](v18, "count");
    v20 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
    v17 = -[DLWGroupTester _parallelCountForServerCount:](
            self,
            "_parallelCountForServerCount:",
            &v19[(_QWORD)-[NSMutableDictionary count](v20, "count")]);
    objc_release(v20);
    objc_release(v18);
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
  if ( v17 <= (unsigned __int64)-[NSMutableDictionary count](v21, "count") )
  {
    v23 = 0;
  }
  else
  {
    v22 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
    v23 = v17 - (_QWORD)-[NSMutableDictionary count](v22, "count");
    objc_release(v22);
  }
  objc_release(v21);
  v24 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
  v25 = (char *)-[NSMutableArray count](v24, "count");
  objc_release(v24);
  if ( (unsigned __int64)v25 >= v23 )
    v26 = (char *)v23;
  else
    v26 = v25;
  if ( v26 )
  {
    v39 = v5;
    v40 = v3;
    for ( i = 0; i != v26; ++i )
    {
      v28 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
      v29 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v28, "objectAtIndexedSubscript:", i));
      objc_release(v28);
      if ( byte_100804E10 == 1 )
      {
        v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v31 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
        v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "localizedDescription"));
        -[DLWLogger log:format:](
          v30,
          "log:format:",
          3,
          CFSTR("group tester <%@> test group server => %@ start => %@"),
          v31,
          v32,
          v7);
        objc_release(v32);
        objc_release(v31);
        objc_release(v30);
      }
      v33 = objc_alloc(&OBJC_CLASS___DLWTestStream);
      v34 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
      v35 = -[DLWTestStream initWithDelegate:queue:server:URL:](
              v33,
              "initWithDelegate:queue:server:URL:",
              self,
              v34,
              v29,
              v7);
      objc_release(v34);
      -[DLWTestStream setTimeout:](v35, "setTimeout:", (double)v16);
      v36 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWTestStream uuid](v35, "uuid"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v36, "setObject:forKeyedSubscript:", v35, v37);
      objc_release(v37);
      objc_release(v36);
      -[DLWTestStream start](v35, "start");
      objc_release(v35);
      objc_release(v29);
    }
    v38 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
    -[NSMutableArray removeObjectsInRange:](v38, "removeObjectsInRange:", 0, v26);
    objc_release(v38);
    v5 = v39;
    v3 = v40;
  }
  objc_release(v7);
  objc_release(v5);
  objc_release(v3);
}
