// -[DLWSnappyStreamReader initWithBlock:] @ 0x1003f3f50
DLWSnappyStreamReader *__cdecl -[DLWSnappyStreamReader initWithBlock:](DLWSnappyStreamReader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSnappyStreamReader *v5; // x20
  void *v6; // x21
  void *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWSnappyStreamReader;
  v5 = -[DLWSnappyStreamReader init](&v9, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    -[DLWSnappyStreamReader setData:](v5, "setData:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    -[DLWSnappyStreamReader setChunk:](v5, "setChunk:", v7);
    objc_release(v7);
    -[DLWSnappyStreamReader setBlock:](v5, "setBlock:", v4);
  }
  objc_release(v4);
  return v5;
}
