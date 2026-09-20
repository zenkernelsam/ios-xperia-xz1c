// -[DLWSceneItem initWithMeta:] @ 0x1000943b0
DLWSceneItem *__cdecl -[DLWSceneItem initWithMeta:](DLWSceneItem *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSceneItem *v5; // x0
  DLWSceneItem *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWSceneItem;
  v5 = -[DLWSceneItem init](&v8, "init");
  v6 = v5;
  if ( v5 )
    -[DLWSceneItem setMeta:](v5, "setMeta:", v4);
  objc_release(v4);
  return v6;
}
