// -[DLWGroupTester _prepareCancelTestingSession] @ 0x100164a90 size=0x130
id __cdecl -[DLWGroupTester _prepareCancelTestingSession](DLWGroupTester *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x19
  NSMutableDictionary *v5; // x21
  NSMutableDictionary *v6; // x21
  NSMutableDictionary *v7; // x21
  id v8; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester streams](self, "streams"));
  v4 = -[NSMutableDictionary copy](v3, "copy");
  objc_release(v3);
  -[DLWGroupTester setStreams:](self, "setStreams:", 0);
  -[DLWGroupTester setServers:](self, "setServers:", 0);
  -[DLWGroupTester setCurrentMinTime:](self, "setCurrentMinTime:", 0.0);
  -[DLWGroupTester setCurrentParallelCount:](self, "setCurrentParallelCount:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  -[DLWGroupTester setFallbackTestContext:](self, "setFallbackTestContext:", 0);
  if ( objc_msgSend(v4, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester waitCloseStreams](self, "waitCloseStreams"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester waitCloseStreams](self, "waitCloseStreams"));
      -[NSMutableDictionary addEntriesFromDictionary:](v7, "addEntriesFromDictionary:", v4);
    }
    else
    {
      v7 = (NSMutableDictionary *)objc_msgSend(v4, "mutableCopy");
      -[DLWGroupTester setWaitCloseStreams:](self, "setWaitCloseStreams:", v7);
    }
    objc_release(v7);
    v8 = objc_retain(v4);
  }
  else
  {
    -[DLWGroupTester _finishCleanupIfNeeded](self, "_finishCleanupIfNeeded");
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}