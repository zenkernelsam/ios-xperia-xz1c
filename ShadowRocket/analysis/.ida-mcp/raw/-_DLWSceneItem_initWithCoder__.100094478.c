// -[DLWSceneItem initWithCoder:] @ 0x100094478
DLWSceneItem *__cdecl -[DLWSceneItem initWithCoder:](DLWSceneItem *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSceneItem *v5; // x20
  void *v6; // x0
  void *v7; // x21
  void *v8; // x2
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWSceneItem;
  v5 = -[DLWSceneItem init](&v10, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectForKey:", CFSTR("meta")));
    v7 = v6;
    if ( v6 )
      v8 = v6;
    else
      v8 = (void *)__NSDictionary0__;
    -[DLWSceneItem setMeta:](v5, "setMeta:", v8);
    objc_release(v7);
  }
  objc_release(v4);
  return v5;
}
