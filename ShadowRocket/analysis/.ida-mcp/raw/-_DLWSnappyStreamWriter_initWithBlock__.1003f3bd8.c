// -[DLWSnappyStreamWriter initWithBlock:] @ 0x1003f3bd8
DLWSnappyStreamWriter *__cdecl -[DLWSnappyStreamWriter initWithBlock:](DLWSnappyStreamWriter *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSnappyStreamWriter *v5; // x20
  void *v6; // x21
  objc_super v8; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWSnappyStreamWriter;
  v5 = -[DLWSnappyStreamWriter init](&v8, "init");
  if ( v5 )
  {
    v6 = objc_msgSend(v4, "copy");
    -[DLWSnappyStreamWriter setBlock:](v5, "setBlock:", v6);
    objc_release(v6);
  }
  objc_release(v4);
  return v5;
}
