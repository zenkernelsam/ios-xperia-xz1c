// -[DLWDNSQueryScheduler initWithQueue:] @ 0x1000a2958
DLWDNSQueryScheduler *__cdecl -[DLWDNSQueryScheduler initWithQueue:](DLWDNSQueryScheduler *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSQueryScheduler *v5; // x0
  DLWDNSQueryScheduler *v6; // x20
  NSMutableSet *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWDNSQueryScheduler;
  v5 = -[DLWDNSQueryScheduler init](&v9, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWDNSQueryScheduler setQueue:](v5, "setQueue:", v4);
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableSet setWithCapacity:](&OBJC_CLASS___NSMutableSet, "setWithCapacity:", 16));
    -[DLWDNSQueryScheduler setQueries:](v6, "setQueries:", v7);
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
