// -[DLWServerManager _readAllServers] @ 0x10006d1ac
void __cdecl -[DLWServerManager _readAllServers](DLWServerManager *self, SEL a2)
{
  double Current; // d8
  id v4; // x20
  id v5; // x0
  void *v6; // x8
  DLWLogger *v7; // x0
  DLWLogger *v8; // x20
  const __CFString *v9; // x8
  NSMutableArray *v10; // x20
  double v11; // d0
  double v12; // d8
  DLWLogger *v13; // x20
  NSMutableArray *v14; // x19

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWServerManager setServerIdChanged:](self, "setServerIdChanged:", 0);
  v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "proxyServerId"));
  v6 = (void *)qword_100801478;
  qword_100801478 = (__int64)v5;
  objc_release(v6);
  objc_release(v4);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = v7;
    v9 = (const __CFString *)qword_100801478;
    if ( !qword_100801478 )
      v9 = CFSTR("<null>");
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("server manager server selected uuid => %@"), v9);
    objc_release(v8);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[DLWServerManager _readServerFileToArray:](self, "_readServerFileToArray:", v10);
  objc_release(v10);
  -[DLWServerManager _prepareServersTable:array:](
    self,
    "_prepareServersTable:array:",
    self->_serversTable,
    self->_servers);
  -[DLWServerManager _updateServerOrGroup:](self, "_updateServerOrGroup:", self->_serversTable);
  v11 = CFAbsoluteTimeGetCurrent();
  if ( byte_100804E10 == 1 )
  {
    v12 = v11 - Current;
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    -[DLWLogger log:format:](
      v13,
      "log:format:",
      3,
      CFSTR("server manager read all servers done => %d time => %f ms"),
      -[NSMutableArray count](v14, "count"),
      v12 * 1000.0);
    objc_release(v14);
    objc_release(v13);
  }
}
