// -[FMStopWordTokenizer openTokenizerCursor:] @ 0x10023f854
void __cdecl -[FMStopWordTokenizer openTokenizerCursor:](FMStopWordTokenizer *self, SEL a2, FMTokenizerCursor *a3)
{
  -[FMTokenizerDelegate openTokenizerCursor:](self->m_baseTokenizer, "openTokenizerCursor:", a3);
}
