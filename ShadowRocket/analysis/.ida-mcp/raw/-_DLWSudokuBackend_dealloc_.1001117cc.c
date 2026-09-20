// -[DLWSudokuBackend dealloc] @ 0x1001117cc size=0x44
void __cdecl -[DLWSudokuBackend dealloc](DLWSudokuBackend *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWSudokuBackend clearClient](self, "clearClient");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSudokuBackend;
  -[DLWSudokuBackend dealloc](&v3, "dealloc");
}