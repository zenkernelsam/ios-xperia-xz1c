// -[DLWDomainTrie init] @ 0x1001d9798
DLWDomainTrie *__cdecl -[DLWDomainTrie init](DLWDomainTrie *self, SEL a2)
{
  DLWDomainTrie *v2; // x19
  const __CFAllocator *Default; // x0
  const __CFAllocator *v4; // x0
  __int64 v5; // x1
  __int64 v6; // x0
  NSMutableArray *wildcards; // x8
  __int64 v8; // x1
  __int64 v9; // x0
  _DLWDomainTrieNode *empty; // x8
  GCDLRUCache *v11; // x0
  GCDLRUCache *lru; // x8
  objc_super v14; // [xsp+0h] [xbp-30h] BYREF

  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWDomainTrie;
  v2 = -[DLWDomainTrie init](&v14, "init");
  if ( v2 )
  {
    Default = CFAllocatorGetDefault();
    v2->_domains = CFDictionaryCreateMutable(
                     Default,
                     0,
                     &kCFTypeDictionaryKeyCallBacks,
                     &kCFTypeDictionaryValueCallBacks);
    v4 = CFAllocatorGetDefault();
    v2->_tmpWildcards = CFDictionaryCreateMutable(
                          v4,
                          0,
                          &kCFTypeDictionaryKeyCallBacks,
                          &kCFTypeDictionaryValueCallBacks);
    v6 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v5);
    wildcards = v2->_wildcards;
    v2->_wildcards = (NSMutableArray *)v6;
    objc_release(wildcards);
    v9 = objc_opt_new(&OBJC_CLASS____DLWDomainTrieNode, v8);
    empty = v2->_empty;
    v2->_empty = (_DLWDomainTrieNode *)v9;
    objc_release(empty);
    v11 = -[GCDLRUCache initWithCapacity:](objc_alloc(&OBJC_CLASS___GCDLRUCache), "initWithCapacity:", 64);
    lru = v2->_lru;
    v2->_lru = v11;
    objc_release(lru);
  }
  return v2;
}
