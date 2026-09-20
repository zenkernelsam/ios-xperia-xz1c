// -[DLWGroupTester _lookupNextPolicy:] @ 0x100164e1c
id __cdecl -[DLWGroupTester _lookupNextPolicy:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  NSMutableArray *v6; // x21
  void *v7; // x22
  DLWPolicyGroup *v8; // x21
  OS_dispatch_queue *v9; // x22
  NSMutableArray *v10; // x22
  id v11; // x20
  void **v13; // [xsp+0h] [xbp-60h] BYREF
  __int64 v14; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v15)(); // [xsp+10h] [xbp-50h]
  void *v16; // [xsp+18h] [xbp-48h]
  id v17; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
    -[NSMutableArray removeObject:](v5, "removeObject:", v4);
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v7 = -[NSMutableArray count](v6, "count");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
    if ( (-[DLWGroupTester flags](self, "flags") & 4) == 0
      && v7 == (void *)1
      && v8
      && -[DLWPolicyGroup speedTest](v8, "speedTest")
      && !-[DLWPolicyGroup isFallback](v8, "isFallback") )
    {
      objc_initWeak(&location, self);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
      v13 = _NSConcreteStackBlock;
      v14 = 3254779904LL;
      v15 = sub_100164FEC;
      v16 = &unk_100718478;
      objc_copyWeak(&v17, &location);
      dispatch_async((dispatch_queue_t)v9, &v13);
      objc_release(v9);
      objc_destroyWeak(&v17);
      objc_destroyWeak(&location);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items", v13, v14, v15, v16));
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v10, "firstObject"));
    objc_release(v10);
    objc_release(v8);
  }
  else
  {
    -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", 0);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupPolicyWithHost:](self, "_lookupPolicyWithHost:", 0));
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}
