// -[DLWDomainTrie dealloc] @ 0x1001d9884
void __cdecl -[DLWDomainTrie dealloc](DLWDomainTrie *self, SEL a2)
{
  __CFDictionary *domains; // x0
  __CFDictionary *tmpWildcards; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  domains = self->_domains;
  if ( domains )
  {
    CFRelease(domains);
    self->_domains = 0;
  }
  tmpWildcards = self->_tmpWildcards;
  if ( tmpWildcards )
  {
    CFRelease(tmpWildcards);
    self->_tmpWildcards = 0;
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWDomainTrie;
  -[DLWDomainTrie dealloc](&v5, "dealloc");
}
