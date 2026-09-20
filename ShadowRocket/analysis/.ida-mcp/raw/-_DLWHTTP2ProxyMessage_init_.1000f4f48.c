// -[DLWHTTP2ProxyMessage init] @ 0x1000f4f48
DLWHTTP2ProxyMessage *__cdecl -[DLWHTTP2ProxyMessage init](DLWHTTP2ProxyMessage *self, SEL a2)
{
  __int64 v2; // x1
  char *v3; // x19
  __int64 v4; // x0
  void *v5; // x8
  __int64 v6; // x1
  __int64 v7; // x0
  void *v8; // x8
  objc_super v10; // [xsp+0h] [xbp-20h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWHTTP2ProxyMessage;
  v3 = -[DLWHTTP2ProxyMessage init](&v10, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v2);
    v5 = (void *)*((_QWORD *)v3 + 1);
    *((_QWORD *)v3 + 1) = v4;
    objc_release(v5);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    v8 = (void *)*((_QWORD *)v3 + 2);
    *((_QWORD *)v3 + 2) = v7;
    objc_release(v8);
    v3[24] = 0;
    *(_QWORD *)(v3 + 28) = -1;
  }
  return (DLWHTTP2ProxyMessage *)v3;
}
