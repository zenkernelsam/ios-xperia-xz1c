// -[DLWTcpMatchScheduler initWithQueue:] @ 0x1000b829c
DLWTcpMatchScheduler *__cdecl -[DLWTcpMatchScheduler initWithQueue:](DLWTcpMatchScheduler *self, SEL a2, id a3)
{
  id v5; // x19
  DLWTcpMatchScheduler *v6; // x0
  DLWTcpMatchScheduler *v7; // x21
  NSMutableDictionary *v8; // x0
  NSMutableDictionary *entries; // x8
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v5 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWTcpMatchScheduler;
  v6 = -[DLWTcpMatchScheduler init](&v11, "init");
  v7 = v6;
  if ( v6 )
  {
    objc_storeStrong((id *)&v6->_queue, a3);
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    entries = v7->_entries;
    v7->_entries = v8;
    objc_release(entries);
  }
  objc_release(v5);
  return v7;
}
