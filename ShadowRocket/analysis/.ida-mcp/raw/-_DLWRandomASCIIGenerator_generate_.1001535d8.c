// -[DLWRandomASCIIGenerator generate] @ 0x1001535d8
id __cdecl -[DLWRandomASCIIGenerator generate](DLWRandomASCIIGenerator *self, SEL a2)
{
  id v3; // x20
  _BYTE *v4; // x21
  NSMutableData *v5; // x22
  _BYTE *v6; // x23
  unsigned __int64 v7; // x24
  objc_super v9; // [xsp+0h] [xbp-60h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWRandomASCIIGenerator;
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
      v6[v7] = aAbcdefghijklmn_4[(unsigned __int8)(v4[v7]
                                                 - 62 * ((unsigned int)(133 * ((unsigned __int8)v4[v7] >> 1)) >> 12))];
      ++v7;
    }
    while ( v7 < -[DLWRandomGeneratorBase size](self, "size") );
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
