// -[FMStopWordTokenizer closeTokenizerCursor:] @ 0x10023f8f4
void __cdecl -[FMStopWordTokenizer closeTokenizerCursor:](FMStopWordTokenizer *self, SEL a2, FMTokenizerCursor *a3)
{
  -[FMTokenizerDelegate closeTokenizerCursor:](self->m_baseTokenizer, "closeTokenizerCursor:", a3);
}
