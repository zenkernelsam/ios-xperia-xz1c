// -[FMTextOffsets initWithDBOffsets:] @ 0x10023b654
FMTextOffsets *__cdecl -[FMTextOffsets initWithDBOffsets:](FMTextOffsets *self, SEL a2, const char *a3)
{
  FMTextOffsets *v4; // x20
  NSString *v5; // x0
  NSString *rawOffsets; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___FMTextOffsets;
  v4 = -[FMTextOffsets init](&v8, "init");
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", a3));
    rawOffsets = v4->_rawOffsets;
    v4->_rawOffsets = v5;
    objc_release(rawOffsets);
  }
  return v4;
}
