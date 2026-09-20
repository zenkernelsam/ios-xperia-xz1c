// -[DLWGroupManager init] @ 0x10010b7c4
DLWGroupManager *__cdecl -[DLWGroupManager init](DLWGroupManager *self, SEL a2)
{
  __int64 v2; // x1
  DLWGroupManager *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWGroupManager;
  v3 = -[DLWGroupManager init](&v6, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v2);
    -[DLWGroupManager setGroups:](v3, "setGroups:", v4);
    objc_release(v4);
    -[DLWGroupManager setIndex:](v3, "setIndex:", 0);
    -[DLWGroupManager setEnabled:](v3, "setEnabled:", 0);
    -[DLWGroupManager reload](v3, "reload");
  }
  return v3;
}
