// -[DLWAmneziaWGJunkManager init] @ 0x100153dac
DLWAmneziaWGJunkManager *__cdecl -[DLWAmneziaWGJunkManager init](DLWAmneziaWGJunkManager *self, SEL a2)
{
  DLWAmneziaWGJunkManager *v2; // x19
  NSMutableArray *v3; // x0
  NSMutableArray *tagGenerators; // x8
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWAmneziaWGJunkManager;
  v2 = -[DLWAmneziaWGJunkManager init](&v6, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    tagGenerators = v2->_tagGenerators;
    v2->_tagGenerators = v3;
    objc_release(tagGenerators);
  }
  return v2;
}
