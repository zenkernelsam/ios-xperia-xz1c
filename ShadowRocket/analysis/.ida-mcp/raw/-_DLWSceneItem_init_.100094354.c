// -[DLWSceneItem init] @ 0x100094354
DLWSceneItem *__cdecl -[DLWSceneItem init](DLWSceneItem *self, SEL a2)
{
  DLWSceneItem *v2; // x0
  DLWSceneItem *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWSceneItem;
  v2 = -[DLWSceneItem init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWSceneItem setMeta:](v2, "setMeta:", __NSDictionary0__);
  return v3;
}
