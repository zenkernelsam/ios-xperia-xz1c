// -[FMSimpleTokenizer initWithLocale:] @ 0x10023f3f4
FMSimpleTokenizer *__cdecl -[FMSimpleTokenizer initWithLocale:](FMSimpleTokenizer *self, SEL a2, __CFLocale *a3)
{
  FMSimpleTokenizer *v4; // x19
  __CFLocale *v5; // x0
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___FMSimpleTokenizer;
  v4 = -[FMSimpleTokenizer init](&v7, "init");
  if ( v4 )
  {
    if ( a3 )
      v5 = (__CFLocale *)CFRetain(a3);
    else
      v5 = CFLocaleCopyCurrent();
    v4->m_locale = v5;
  }
  return v4;
}
