// -[FMDatabase dealloc] @ 0x100238388
void __cdecl -[FMDatabase dealloc](FMDatabase *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[FMDatabase close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___FMDatabase;
  -[FMDatabase dealloc](&v3, "dealloc");
}
