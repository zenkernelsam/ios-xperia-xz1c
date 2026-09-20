// -[DLWSceneManager init] @ 0x1000a1c7c
DLWSceneManager *__cdecl -[DLWSceneManager init](DLWSceneManager *self, SEL a2)
{
  __int64 v2; // x1
  DLWSceneManager *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWSceneManager;
  v3 = -[DLWSceneManager init](&v6, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v2);
    -[DLWSceneManager setScenes:](v3, "setScenes:", v4);
    objc_release(v4);
    -[DLWSceneManager reload](v3, "reload");
  }
  return v3;
}
