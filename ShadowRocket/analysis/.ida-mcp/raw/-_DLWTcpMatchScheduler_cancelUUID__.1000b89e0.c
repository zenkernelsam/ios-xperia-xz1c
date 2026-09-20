// -[DLWTcpMatchScheduler cancelUUID:] @ 0x1000b89e0
void __cdecl -[DLWTcpMatchScheduler cancelUUID:](DLWTcpMatchScheduler *self, SEL a2, id a3)
{
  id v4; // x20
  NSNumber *v5; // x21
  unsigned int v6; // w22
  NSMutableDictionary *v7; // x21

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler scheduledUUID](self, "scheduledUUID"));
    v6 = -[NSNumber isEqualToNumber:](v5, "isEqualToNumber:", v4);
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
    -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v4);
    objc_release(v7);
    if ( v6 )
      -[DLWTcpMatchScheduler scheduleNextDeadline](self, "scheduleNextDeadline");
  }
  objc_release(v4);
}
