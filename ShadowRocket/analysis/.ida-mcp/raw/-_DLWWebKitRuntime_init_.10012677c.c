// -[DLWWebKitRuntime init] @ 0x10012677c
DLWWebKitRuntime *__cdecl -[DLWWebKitRuntime init](DLWWebKitRuntime *self, SEL a2)
{
  DLWWebKitRuntime *v2; // x0
  DLWWebKitRuntime *v3; // x19
  NSMutableArray *v4; // x0
  NSMutableArray *pendingJavaScripts; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWWebKitRuntime;
  v2 = -[DLWWebKitRuntime init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_idleTimeout = 60.0;
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    pendingJavaScripts = v3->_pendingJavaScripts;
    v3->_pendingJavaScripts = v4;
    objc_release(pendingJavaScripts);
  }
  return v3;
}
