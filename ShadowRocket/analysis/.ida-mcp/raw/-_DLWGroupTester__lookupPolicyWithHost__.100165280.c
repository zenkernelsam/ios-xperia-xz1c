// -[DLWGroupTester _lookupPolicyWithHost:] @ 0x100165280
id __cdecl -[DLWGroupTester _lookupPolicyWithHost:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  DLWPolicyGroup *v5; // x20
  double Current; // d8
  int v7; // w22
  NSString *v8; // x23
  double v9; // d0
  const __CFString *v10; // x22
  NSString *v11; // x0
  NSArray *v12; // x22
  id v13; // x23
  DLWLogger *v14; // x23
  id v15; // x24
  NSString *v16; // x25
  DLWLogger *v17; // x22
  id v18; // x23
  NSString *v19; // x24
  OS_dispatch_queue *v20; // x22
  NSMutableArray *v21; // x22
  void *v22; // x23
  unsigned __int64 v23; // x22
  NSMutableArray *v24; // x23
  void *v25; // x24
  NSMutableArray *v26; // x23
  NSMutableArray *v27; // x22
  GCDLRUCache *v28; // x24
  NSMutableArray *v29; // x23
  DLWLogger *v30; // x24
  id v31; // x25
  NSMutableArray *v32; // x24
  unsigned __int8 v33; // w25
  NSMutableArray *v34; // x0
  GCDLRUCache *v35; // x24
  NSString *v36; // x21
  NSMutableArray *v37; // x22
  uint32_t v38; // w23
  _QWORD block[4]; // [xsp+20h] [xbp-80h] BYREF
  id v41; // [xsp+40h] [xbp-60h] BYREF
  id location; // [xsp+48h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  if ( !v5 )
    goto LABEL_35;
  if ( (-[DLWGroupTester flags](self, "flags") & 4) != 0 )
  {
    if ( !-[DLWPolicyGroup isFallback](v5, "isFallback") )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedName](v5, "selectedName"));
LABEL_36:
      v36 = v11;
      goto LABEL_37;
    }
LABEL_35:
    v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
    goto LABEL_36;
  }
  Current = CFAbsoluteTimeGetCurrent();
  v7 = -[DLWPolicyGroup interval](v5, "interval");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
  objc_release(v8);
  if ( v8 )
  {
    -[DLWGroupTester lastActive](self, "lastActive");
    if ( Current - v9 <= (double)v7 )
      goto LABEL_19;
    -[DLWGroupTester setLastActive:](self, "setLastActive:", Current);
    -[DLWGroupTester _resetPolicyGroup](self, "_resetPolicyGroup");
    if ( byte_100804E10 == 1 )
    {
      v10 = CFSTR("group tester <%@> update policy => %@");
LABEL_14:
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
      -[DLWLogger log:format:](v14, "log:format:", 3, v10, v15, v16);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
    }
  }
  else
  {
    -[DLWGroupTester setLastActive:](self, "setLastActive:", Current);
    if ( -[DLWPolicyGroup isFallback](v5, "isFallback") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup items](v5, "items"));
      v13 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v12, "firstObject"));
      -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v13);
      objc_release(v13);
    }
    else
    {
      v12 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](v5, "selectedItem"));
      -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v12);
    }
    objc_release(v12);
    -[DLWGroupTester _resetPolicyGroup](self, "_resetPolicyGroup");
    if ( (byte_100804E10 & 1) != 0 )
    {
      v10 = CFSTR("group tester <%@> reset policy => %@");
      goto LABEL_14;
    }
  }
  if ( -[DLWPolicyGroup speedTest](v5, "speedTest") )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
      -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("group tester <%@> test policy => %@"), v18, v19);
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
    }
    objc_initWeak(&location, self);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100165850;
    block[3] = &unk_100718478;
    objc_copyWeak(&v41, &location);
    dispatch_async((dispatch_queue_t)v20, block);
    objc_release(v20);
    objc_destroyWeak(&v41);
    objc_destroyWeak(&location);
  }
LABEL_19:
  v21 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v22 = -[NSMutableArray count](v21, "count");
  objc_release(v21);
  if ( !v22 )
    goto LABEL_35;
  if ( !-[DLWPolicyGroup isLoadBalance](v5, "isLoadBalance") )
  {
    if ( -[DLWPolicyGroup isRandom](v5, "isRandom") )
    {
      if ( v4 )
      {
        v37 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
        v38 = arc4random_uniform((uint32_t)-[NSMutableArray count](v37, "count"));
        objc_release(v37);
        v27 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
        v36 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndex:](v27, "objectAtIndex:", v38));
        goto LABEL_34;
      }
      goto LABEL_38;
    }
    goto LABEL_35;
  }
  if ( !v4 )
  {
LABEL_38:
    v11 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](v5, "selectedItem"));
    goto LABEL_36;
  }
  v23 = -[DLWGroupTester policyIndex](self, "policyIndex");
  v24 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v25 = -[NSMutableArray count](v24, "count");
  objc_release(v24);
  if ( v23 >= (unsigned __int64)v25 )
    -[DLWGroupTester setPolicyIndex:](self, "setPolicyIndex:", 0);
  v26 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v27 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndex:](v26, "objectAtIndex:", -[DLWGroupTester policyIndex](self, "policyIndex")));
  objc_release(v26);
  v28 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester cache](self, "cache"));
  v29 = (NSMutableArray *)objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:object:](v28, "objectForKey:object:", v4, v27));
  objc_release(v28);
  if ( byte_100804E10 == 1 )
  {
    v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v31 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
    -[DLWLogger log:format:](
      v30,
      "log:format:",
      3,
      CFSTR("group tester <%@> load balance host => %@ policy => %@ hit => %@"),
      v31,
      v4,
      v27,
      v29);
    objc_release(v31);
    objc_release(v30);
  }
  if ( ((unsigned int)-[NSMutableArray isEqualToString:](v27, "isEqualToString:", v29) & 1) != 0 )
    goto LABEL_29;
  v32 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v33 = (unsigned __int8)-[NSMutableArray containsObject:](v32, "containsObject:", v29);
  objc_release(v32);
  v34 = v29;
  if ( (v33 & 1) == 0 )
  {
    v35 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester cache](self, "cache"));
    -[GCDLRUCache setObject:forKey:](v35, "setObject:forKey:", v27, v4);
    objc_release(v35);
LABEL_29:
    -[DLWGroupTester setPolicyIndex:](
      self,
      "setPolicyIndex:",
      (char *)-[DLWGroupTester policyIndex](self, "policyIndex") + 1);
    v34 = v27;
  }
  v36 = objc_retain(v34);
  objc_release(v29);
LABEL_34:
  objc_release(v27);
LABEL_37:
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v36);
}
