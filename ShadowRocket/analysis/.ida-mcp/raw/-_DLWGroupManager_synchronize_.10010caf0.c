// -[DLWGroupManager synchronize] @ 0x10010caf0
bool __cdecl -[DLWGroupManager synchronize](DLWGroupManager *self, SEL a2)
{
  id v3; // x19
  void *v4; // x20
  unsigned int v5; // w21
  id v6; // x22
  id v7; // x23
  DLWNetworkUsageMonitor *v8; // x0
  SEL v9; // x1
  id v10; // x23
  NSDictionary *v11; // x24
  const __CFString *v13; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v14; // [xsp+10h] [xbp-40h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager dictionary](self, "dictionary"));
  v4 = objc_msgSend(v3, "fnv1a32");
  v5 = -[DLWGroupManager checksum](self, "checksum");
  if ( (_DWORD)v4 != v5 )
  {
    -[DLWGroupManager setChecksum:](self, "setChecksum:", v4);
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSKeyedArchiver safe_archivedDataWithRootObject:](
             &OBJC_CLASS___NSKeyedArchiver,
             "safe_archivedDataWithRootObject:",
             v3));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groupsFile](self, "groupsFile"));
    objc_msgSend(v6, "writeToFile:atomically:", v7, 1);
    objc_release(v7);
    if ( -[DLWNetworkUsageMonitor isRunning]_0(v8, v9) )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWMessageContext sharedContext](&OBJC_CLASS___DLWMessageContext, "sharedContext"));
      v13 = CFSTR("action");
      v14 = CFSTR("DLWGroupSettingsReloadAction");
      v11 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                &v14,
                &v13,
                1));
      objc_msgSend(v10, "postTunnelMessage:", v11);
      objc_release(v11);
      objc_release(v10);
    }
    objc_release(v6);
  }
  objc_release(v3);
  return (_DWORD)v4 != v5;
}
