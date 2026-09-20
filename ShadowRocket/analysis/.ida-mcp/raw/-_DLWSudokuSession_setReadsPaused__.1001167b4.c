// -[DLWSudokuSession setReadsPaused:] @ 0x1001167b4 size=0x50
void __cdecl -[DLWSudokuSession setReadsPaused:](DLWSudokuSession *self, SEL a2, bool a3)
{
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWSudokuSession;
  -[DLWMuxSession setReadsPaused:](&v5, "setReadsPaused:");
  if ( !a3 )
    -[DLWSudokuSession continueRead](self, "continueRead");
}