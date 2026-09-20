// -[DLWSudokuSession dealloc] @ 0x10011573c size=0x44
void __cdecl -[DLWSudokuSession dealloc](DLWSudokuSession *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  -[DLWMuxSession invalidateIfNeededForDealloc](self, "invalidateIfNeededForDealloc");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWSudokuSession;
  -[DLWMuxSession dealloc](&v3, "dealloc");
}