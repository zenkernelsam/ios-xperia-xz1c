// -[DLWGroupTester _reset] @ 0x10016461c
void __cdecl -[DLWGroupTester _reset](DLWGroupTester *self, SEL a2)
{
  DLWPolicyGroup *v3; // x19
  DLWGroup *v4; // x0
  DLWGroup *v5; // x20
  DLWPolicyGroup *v6; // x21
  NSMutableDictionary *v7; // x23
  id v8; // x21
  id v9; // x23
  unsigned int v10; // w24
  NSMutableArray *v11; // x24
  void *v12; // x25
  NSMutableArray *v13; // x24
  void *v14; // x25
  GCDLRUCache *cache; // x0
  OS_dispatch_queue *v16; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-88h] BYREF
  id v18; // [xsp+28h] [xbp-68h]
  id v19; // [xsp+30h] [xbp-60h]
  id v20; // [xsp+38h] [xbp-58h] BYREF
  char v21; // [xsp+40h] [xbp-50h]
  id location; // [xsp+48h] [xbp-48h] BYREF

  -[DLWGroupTester setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
  v5 = v4;
  if ( v3 )
  {
    v6 = objc_retain(v3);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
    if ( -[NSMutableDictionary count](v7, "count") )
    {
      objc_release(v7);
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester servers](self, "servers"));
      v12 = -[NSMutableArray count](v11, "count");
      objc_release(v11);
      objc_release(v7);
      if ( !v12 )
      {
        v9 = 0;
        goto LABEL_9;
      }
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _prepareCancelTestingSession](self, "_prepareCancelTestingSession"));
LABEL_9:
    if ( -[DLWPolicyGroup isFallback](v6, "isFallback") )
    {
      -[DLWGroupTester _resetPolicyGroup](self, "_resetPolicyGroup");
      v13 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v13, "firstObject"));
      -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v14);
      objc_release(v14);
    }
    else
    {
      v13 = (NSMutableArray *)objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](v6, "selectedItem"));
      -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v13);
    }
    objc_release(v13);
    cache = self->_cache;
    if ( cache )
      -[GCDLRUCache removeAllObjects](cache, "removeAllObjects");
    if ( v5 )
      v10 = 1;
    else
      v10 = -[DLWPolicyGroup speedTest](v6, "speedTest");
    goto LABEL_17;
  }
  if ( v4 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroup selectedServerId](objc_retain(v4), "selectedServerId"));
    -[DLWGroupTester setLastServerId:](self, "setLastServerId:", v8);
    objc_release(v8);
  }
  v9 = 0;
  v10 = v5 != 0;
  v6 = (DLWPolicyGroup *)v5;
LABEL_17:
  if ( objc_msgSend(v9, "count") || v10 )
  {
    objc_initWeak(&location, self);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001648E0;
    block[3] = &unk_10071CBB8;
    objc_copyWeak(&v20, &location);
    v18 = objc_retain(v9);
    v21 = v10;
    v19 = objc_retain(v6);
    dispatch_async((dispatch_queue_t)v16, block);
    objc_release(v16);
    objc_release(v19);
    objc_release(v18);
    objc_destroyWeak(&v20);
    objc_destroyWeak(&location);
  }
  objc_release(v6);
  objc_release(v9);
  objc_release(v5);
  objc_release(v3);
}
