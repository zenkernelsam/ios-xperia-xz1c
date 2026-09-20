// -[FMStopWordTokenizer .cxx_destruct] @ 0x10023f910
void __cdecl -[FMStopWordTokenizer .cxx_destruct](FMStopWordTokenizer *self, SEL a2)
{
  objc_storeStrong((id *)&self->m_words, 0);
  objc_storeStrong((id *)&self->m_baseTokenizer, 0);
}
