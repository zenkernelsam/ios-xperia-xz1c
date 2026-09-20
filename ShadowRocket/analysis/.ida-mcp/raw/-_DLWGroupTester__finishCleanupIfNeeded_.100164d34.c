// -[DLWGroupTester _finishCleanupIfNeeded] @ 0x100164d34
void __cdecl -[DLWGroupTester _finishCleanupIfNeeded](DLWGroupTester *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x20
  NSMutableArray *v6; // x20

  if ( (-[DLWGroupTester flags](self, "flags") & 1) != 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester waitCloseStreams](self, "waitCloseStreams"));
    v4 = -[NSMutableDictionary count](v3, "count");
    objc_release(v3);
    if ( !v4 )
    {
      -[DLWGroupTester setStreams:](self, "setStreams:", 0);
      -[DLWGroupTester setWaitCloseStreams:](self, "setWaitCloseStreams:", 0);
      -[DLWGroupTester setServers:](self, "setServers:", 0);
      -[DLWGroupTester setCurrentMinTime:](self, "setCurrentMinTime:", 0.0);
      -[DLWGroupTester setCurrentParallelCount:](self, "setCurrentParallelCount:", 0);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
      -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
      objc_release(v5);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
      -[NSMutableArray removeAllObjects](v6, "removeAllObjects");
      objc_release(v6);
      -[DLWGroupTester setClosingSelfRetain:](self, "setClosingSelfRetain:", 0);
    }
  }
}
