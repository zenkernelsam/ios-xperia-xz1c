// -[DLWScriptItemGroup initWithIsHTTP:] @ 0x100086624
DLWScriptItemGroup *__cdecl -[DLWScriptItemGroup initWithIsHTTP:](DLWScriptItemGroup *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  __int64 v4; // x1
  DLWScriptItemGroup *v5; // x19
  bool v6; // zf
  __int64 v7; // x20
  _QWORD *v8; // x8
  __int64 v9; // x0
  void *v10; // x8
  objc_super v12; // [xsp+0h] [xbp-20h] BYREF

  v3 = a3;
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWScriptItemGroup;
  v5 = -[DLWScriptItemGroup init](&v12, "init");
  if ( v5 )
  {
    v6 = !v3;
    if ( v3 )
      v7 = 8;
    else
      v7 = 16;
    v8 = &classRef_NSMutableArray;
    if ( v6 )
      v8 = &classRef_NSMutableDictionary;
    v9 = objc_opt_new(*v8, v4);
    v10 = *(Class *)((char *)&v5->super.isa + v7);
    *(Class *)((char *)&v5->super.isa + v7) = (Class)v9;
    objc_release(v10);
  }
  return v5;
}
