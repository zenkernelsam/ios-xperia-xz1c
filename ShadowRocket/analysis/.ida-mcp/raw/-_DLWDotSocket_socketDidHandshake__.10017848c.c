// -[DLWDotSocket socketDidHandshake:] @ 0x10017848c size=0x20c
void __cdecl -[DLWDotSocket socketDidHandshake:](DLWDotSocket *self, SEL a2, id a3)
{
  NSMutableArray *v4; // x20
  void *v5; // x21
  NSMutableArray *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *v10; // x23
  NSMutableArray *v11; // x20
  DLWDNSSocketDelegate *v12; // x0
  DLWDNSSocketDelegate *v13; // x20
  OS_dispatch_queue *v14; // x21
  _QWORD v15[4]; // [xsp+0h] [xbp-130h] BYREF
  id v16; // [xsp+20h] [xbp-110h]
  DLWDotSocket *v17; // [xsp+28h] [xbp-108h]
  __int128 v18; // [xsp+30h] [xbp-100h] BYREF
  __int128 v19; // [xsp+40h] [xbp-F0h]
  __int128 v20; // [xsp+50h] [xbp-E0h]
  __int128 v21; // [xsp+60h] [xbp-D0h]
  _BYTE v22[128]; // [xsp+78h] [xbp-B8h] BYREF

  -[DLWDotSocket setUpgraded:](self, "setUpgraded:", 0);
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
  -[DLWDotSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packets](self, "packets"));
  v5 = -[NSMutableArray count](v4, "count");
  objc_release(v4);
  if ( v5 )
  {
    v20 = 0u;
    v21 = 0u;
    v18 = 0u;
    v19 = 0u;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packets](self, "packets"));
    v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v6,
           "countByEnumeratingWithState:objects:count:",
           &v18,
           v22,
           16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v19;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v19 != v9 )
            objc_enumerationMutation(v6);
          -[DLWDotSocket writeSocketData:](
            self,
            "writeSocketData:",
            *(_QWORD *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v10));
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v18,
               v22,
               16);
      }
      while ( v8 );
    }
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packets](self, "packets"));
    -[NSMutableArray removeAllObjects](v11, "removeAllObjects");
    objc_release(v11);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v13 = v12;
  if ( v12 && (objc_opt_respondsToSelector(v12, "dnsSocket:didConnectToServer:") & 1) != 0 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_100178698;
    v15[3] = &unk_1007186A0;
    v16 = objc_retain(v13);
    v17 = self;
    dispatch_async((dispatch_queue_t)v14, v15);
    objc_release(v14);
    objc_release(v16);
  }
  objc_release(v13);
}