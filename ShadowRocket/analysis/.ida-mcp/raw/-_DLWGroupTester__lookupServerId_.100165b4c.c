// -[DLWGroupTester _lookupServerId] @ 0x100165b4c
id __cdecl -[DLWGroupTester _lookupServerId](DLWGroupTester *self, SEL a2)
{
  DLWGroup *v3; // x19
  double Current; // d8
  int v5; // w22
  NSArray *v6; // x23
  void *v7; // x21
  NSString *v8; // x23
  double v9; // d0
  NSString *v10; // x0
  NSString *v11; // x20
  NSString *v12; // x22
  void *v13; // x23
  NSMutableArray *v14; // x0
  NSMutableArray *v15; // x22
  void *v16; // x2
  DLWLogger *v17; // x22
  id v18; // x23
  NSString *v19; // x24
  OS_dispatch_queue *v20; // x22
  _QWORD block[4]; // [xsp+18h] [xbp-78h] BYREF
  id v23; // [xsp+38h] [xbp-58h]
  id v24; // [xsp+40h] [xbp-50h] BYREF
  id location; // [xsp+48h] [xbp-48h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
  if ( v3 )
  {
    if ( (-[DLWGroupTester flags](self, "flags") & 4) == 0 )
    {
      Current = CFAbsoluteTimeGetCurrent();
      v5 = -[DLWGroup interval](v3, "interval");
      v6 = objc_retainAutoreleasedReturnValue(-[DLWGroup items](v3, "items"));
      v7 = -[NSArray copy](v6, "copy");
      objc_release(v6);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
      objc_release(v8);
      if ( v8 )
      {
        -[DLWGroupTester lastActive](self, "lastActive");
        if ( Current - v9 <= (double)v5 )
        {
LABEL_20:
          v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
          objc_release(v7);
          goto LABEL_21;
        }
        -[DLWGroupTester setLastActive:](self, "setLastActive:", Current);
      }
      else
      {
        -[DLWGroupTester setLastActive:](self, "setLastActive:", Current);
        v12 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](v3, "selected"));
        if ( v12 )
        {
          -[DLWGroupTester setLastServerId:](self, "setLastServerId:", v12);
        }
        else
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "firstObject"));
          -[DLWGroupTester setLastServerId:](self, "setLastServerId:", v13);
          objc_release(v13);
        }
        objc_release(v12);
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
      v15 = v14;
      if ( v7 )
        v16 = v7;
      else
        v16 = (void *)__NSArray0__;
      -[NSMutableArray setArray:](v14, "setArray:", v16);
      objc_release(v15);
      if ( -[DLWGroup speedTest](v3, "speedTest") )
      {
        if ( byte_100804E10 == 1 )
        {
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
          -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("group tester <%@> test group server id %@"), v18, v19);
          objc_release(v19);
          objc_release(v18);
          objc_release(v17);
        }
        objc_initWeak(&location, self);
        v20 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_100165E48;
        block[3] = &unk_100718F80;
        objc_copyWeak(&v24, &location);
        v23 = objc_retain(v3);
        dispatch_async((dispatch_queue_t)v20, block);
        objc_release(v20);
        objc_release(v23);
        objc_destroyWeak(&v24);
        objc_destroyWeak(&location);
      }
      goto LABEL_20;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](v3, "selected"));
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
  }
  v11 = v10;
LABEL_21:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v11);
}
