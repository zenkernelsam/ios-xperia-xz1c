// -[DLWRandomDigitGenerator generate] @ 0x1001536e4
id __cdecl -[DLWRandomDigitGenerator generate](DLWRandomDigitGenerator *self, SEL a2)
{
  id v3; // x20
  _BYTE *v4; // x21
  NSMutableData *v5; // x22
  _BYTE *v6; // x23
  unsigned __int64 v7; // x24
  objc_super v9; // [xsp+0h] [xbp-50h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWRandomDigitGenerator;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRandomGeneratorBase generate](&v9, "generate"));
  v4 = objc_msgSend(objc_retainAutorelease(v3), "bytes");
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithLength:](
           &OBJC_CLASS___NSMutableData,
           "dataWithLength:",
           -[DLWRandomGeneratorBase size](self, "size")));
  v6 = -[NSMutableData mutableBytes](objc_retainAutorelease(v5), "mutableBytes");
  if ( -[DLWRandomGeneratorBase size](self, "size") )
  {
    v7 = 0;
    do
    {
      v6[v7] = (v4[v7] % 0xAu) | 0x30;
      ++v7;
    }
    while ( v7 < -[DLWRandomGeneratorBase size](self, "size") );
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
