// -[DLWMuxSession removeStreamId:] @ 0x1000bbb8c size=0x1ac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxSession removeStreamId:](DLWMuxSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  NSMutableIndexSet *v5; // x22
  NSMutableIndexSet *v6; // x23
  unsigned int v7; // w24
  NSMutableIndexSet *v8; // x22
  NSMutableIndexSet *v9; // x22
  NSMutableIndexSet *v10; // x21
  void *v11; // x22
  DLWLogger *v12; // x21
  NSString *v13; // x22

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v5, "containsIndex:", (unsigned int)v3) )
  {
    objc_release(v5);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    v7 = (unsigned int)-[NSMutableIndexSet containsIndex:](v6, "containsIndex:", (unsigned int)v3);
    objc_release(v6);
    objc_release(v5);
    if ( !v7 )
      return;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  -[NSMutableIndexSet removeIndex:](v8, "removeIndex:", (unsigned int)v3);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
  -[NSMutableIndexSet removeIndex:](v9, "removeIndex:", (unsigned int)v3);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v11 = -[NSMutableIndexSet count](v10, "count");
  objc_release(v10);
  if ( !v11 )
  {
    -[DLWMuxSession setReadsPaused:](self, "setReadsPaused:", 0);
    -[DLWMuxSession markSessionIdle](self, "markSessionIdle");
    -[DLWMuxSession resumeIdleTimer](self, "resumeIdleTimer");
  }
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v12,
      "log:format:",
      3,
      CFSTR("mux session <%@> remove stream => %u total => %lu"),
      v13,
      v3,
      -[DLWMuxSession total](self, "total"));
    objc_release(v13);
    objc_release(v12);
  }
}