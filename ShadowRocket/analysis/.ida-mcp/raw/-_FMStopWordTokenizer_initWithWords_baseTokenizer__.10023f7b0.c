// -[FMStopWordTokenizer initWithWords:baseTokenizer:] @ 0x10023f7b0
FMStopWordTokenizer *__cdecl -[FMStopWordTokenizer initWithWords:baseTokenizer:](
        FMStopWordTokenizer *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x21
  FMStopWordTokenizer *v8; // x22
  NSSet *v9; // x0
  NSSet *m_words; // x8
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___FMStopWordTokenizer;
  v8 = -[FMStopWordTokenizer init](&v12, "init");
  if ( v8 )
  {
    v9 = (NSSet *)objc_msgSend(v6, "copy");
    m_words = v8->m_words;
    v8->m_words = v9;
    objc_release(m_words);
    objc_storeStrong((id *)&v8->m_baseTokenizer, a4);
  }
  objc_release(v7);
  objc_release(v6);
  return v8;
}
