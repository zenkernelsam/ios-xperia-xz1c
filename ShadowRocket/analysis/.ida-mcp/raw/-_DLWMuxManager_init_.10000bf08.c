// -[DLWMuxManager init] @ 0x10000bf08
DLWMuxManager *__cdecl -[DLWMuxManager init](DLWMuxManager *self, SEL a2)
{
  DLWMuxManager *v2; // x0
  DLWMuxManager *v3; // x19
  NSMutableDictionary *v4; // x20
  NSMutableDictionary *v5; // x20
  NSMutableDictionary *v6; // x20
  id v7; // x20
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWMuxManager;
  v2 = -[DLWMuxManager init](&v9, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWMuxManager setNextStreamId:](v2, "setNextStreamId:", 1);
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             4));
    -[DLWMuxManager setGroups:](v3, "setGroups:", v4);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             4));
    -[DLWMuxManager setCloseWaitSessions:](v3, "setCloseWaitSessions:", v5);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             16));
    -[DLWMuxManager setConnections:](v3, "setConnections:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue((id)sub_10000A804());
    -[DLWMuxManager setQueue:](v3, "setQueue:", v7);
    objc_release(v7);
  }
  return v3;
}
