// -[FMDatabase initWithPath:] @ 0x1002382d8
FMDatabase *__cdecl -[FMDatabase initWithPath:](FMDatabase *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x20
  void *v6; // x0
  void *v7; // x8
  void *v8; // x0
  void *v9; // x8
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___FMDatabase;
  v5 = -[FMDatabase init](&v11, "init");
  if ( v5 )
  {
    v6 = objc_msgSend(v4, "copy");
    v7 = (void *)*((_QWORD *)v5 + 10);
    *((_QWORD *)v5 + 10) = v6;
    objc_release(v7);
    v8 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSMutableSet), "init");
    v9 = (void *)*((_QWORD *)v5 + 4);
    *((_QWORD *)v5 + 4) = v8;
    objc_release(v9);
    *((_QWORD *)v5 + 1) = 0;
    *(_WORD *)(v5 + 59) = 256;
    *((_QWORD *)v5 + 8) = 0x4000000000000000LL;
    v5[61] = 0;
  }
  objc_release(v4);
  return (FMDatabase *)v5;
}
