// -[FMSimpleTokenizer dealloc] @ 0x10023f458
void __cdecl -[FMSimpleTokenizer dealloc](FMSimpleTokenizer *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  CFRelease(self->m_locale);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___FMSimpleTokenizer;
  -[FMSimpleTokenizer dealloc](&v3, "dealloc");
}
