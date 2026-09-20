// -[DLWScriptItem init] @ 0x100004bec
DLWScriptItem *__cdecl -[DLWScriptItem init](DLWScriptItem *self, SEL a2)
{
  DLWScriptItem *v2; // x19
  NSUUID *v3; // x20
  NSString *v4; // x21
  dispatch_semaphore_t v5; // x20
  objc_super v7; // [xsp+0h] [xbp-30h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWScriptItem;
  v2 = -[DLWScriptItem init](&v7, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v3, "UUIDString"));
    -[DLWScriptItem setUuid:](v2, "setUuid:", v4);
    objc_release(v4);
    objc_release(v3);
    v5 = dispatch_semaphore_create(1);
    -[DLWScriptItem setLock:](v2, "setLock:", v5);
    objc_release(v5);
    -[DLWScriptItem setSchedulingEnabled:](v2, "setSchedulingEnabled:", 1);
  }
  return v2;
}
