// -[DLWDomainTrie cleanup] @ 0x1001d9b50
void __cdecl -[DLWDomainTrie cleanup](DLWDomainTrie *self, SEL a2)
{
  __CFDictionary *tmpWildcards; // x0

  tmpWildcards = self->_tmpWildcards;
  if ( tmpWildcards )
  {
    CFRelease(tmpWildcards);
    self->_tmpWildcards = 0;
  }
}
