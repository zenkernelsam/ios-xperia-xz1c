// -[DLWRegexRule dealloc] @ 0x100101d18
void __cdecl -[DLWRegexRule dealloc](DLWRegexRule *self, SEL a2)
{
  real_pcre *re; // x0
  pcre_extra *extra; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  re = self->re;
  if ( re )
  {
    pcre_free(re);
    self->re = 0;
  }
  extra = self->extra;
  if ( extra )
  {
    pcre_free_study(extra, a2);
    self->extra = 0;
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWRegexRule;
  -[DLWRegexRule dealloc](&v5, "dealloc");
}
