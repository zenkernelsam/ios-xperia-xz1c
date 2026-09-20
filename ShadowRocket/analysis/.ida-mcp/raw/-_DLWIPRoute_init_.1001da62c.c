// -[DLWIPRoute init] @ 0x1001da62c
DLWIPRoute *__cdecl -[DLWIPRoute init](DLWIPRoute *self, SEL a2)
{
  __int64 v2; // x1
  DLWIPRoute *v3; // x19
  void *v4; // x20
  __int64 v5; // x1
  void *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-30h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWIPRoute;
  v3 = -[DLWIPRoute init](&v8, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v2);
    -[DLWIPRoute setIPv4Routes:](v3, "setIPv4Routes:", v4);
    objc_release(v4);
    v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v5);
    -[DLWIPRoute setIPv6Routes:](v3, "setIPv6Routes:", v6);
    objc_release(v6);
  }
  return v3;
}
