// -[FMSimpleTokenizer openTokenizerCursor:] @ 0x10023f4a0
void __cdecl -[FMSimpleTokenizer openTokenizerCursor:](FMSimpleTokenizer *self, SEL a2, FMTokenizerCursor *a3)
{
  __CFString *var1; // x21
  CFRange v6; // 0:x2.16

  a3->var3 = CFStringCreateMutable(0, 0);
  var1 = a3->var1;
  v6.length = CFStringGetLength(var1);
  v6.location = 0;
  a3->var4 = CFStringTokenizerCreate(0, var1, v6, 0, self->m_locale);
}
