// -[DLWTrieRule init] @ 0x1001a4c40
DLWTrieRule *__cdecl -[DLWTrieRule init](DLWTrieRule *self, SEL a2)
{
  DLWTrieRule *result; // x0
  objc_super v3; // [xsp+0h] [xbp-10h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTrieRule;
  result = -[DLWTrieRule init](&v3, "init");
  if ( result )
  {
    result->_lock._os_unfair_lock_opaque = 0;
    result->trie = 0;
  }
  return result;
}
