// -[DLWSudokuWritePacket initWithData:tag:] @ 0x100115454
DLWSudokuWritePacket *__cdecl -[DLWSudokuWritePacket initWithData:tag:](
        DLWSudokuWritePacket *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  id v7; // x20
  DLWSudokuWritePacket *v8; // x0
  DLWSudokuWritePacket *v9; // x22
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v7 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWSudokuWritePacket;
  v8 = -[DLWSudokuWritePacket init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    objc_storeStrong((id *)&v8->_data, a3);
    v9->_tag = a4;
  }
  objc_release(v7);
  return v9;
}
