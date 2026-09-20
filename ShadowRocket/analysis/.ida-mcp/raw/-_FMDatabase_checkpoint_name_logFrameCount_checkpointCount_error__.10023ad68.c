// -[FMDatabase checkpoint:name:logFrameCount:checkpointCount:error:] @ 0x10023ad68
bool __cdecl -[FMDatabase checkpoint:name:logFrameCount:checkpointCount:error:](
        FMDatabase *self,
        SEL a2,
        int a3,
        id a4,
        int *a5,
        int *a6,
        id *a7)
{
  id v12; // x19
  int v13; // w21
  id v14; // x22

  v12 = objc_retain(a4);
  v13 = sqlite3_wal_checkpoint_v2(
          (sqlite3 *)self->_db,
          (const char *)objc_msgSend(objc_retainAutorelease(v12), "UTF8String"),
          a3,
          a5,
          a6);
  if ( v13 )
  {
    if ( a7 )
      *a7 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[FMDatabase lastError](self, "lastError")));
    if ( -[FMDatabase logsErrors](self, "logsErrors") )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[FMDatabase lastErrorMessage](self, "lastErrorMessage"));
      NSLog(&CFSTR("%@").isa, v14);
      objc_release(v14);
    }
    if ( -[FMDatabase crashOnErrors](self, "crashOnErrors") )
      abort();
  }
  objc_release(v12);
  return v13 == 0;
}
