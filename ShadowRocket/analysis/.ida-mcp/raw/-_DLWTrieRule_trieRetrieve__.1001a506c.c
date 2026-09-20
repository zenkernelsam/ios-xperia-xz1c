// -[DLWTrieRule trieRetrieve:] @ 0x1001a506c
unsigned __int64 __cdecl -[DLWTrieRule trieRetrieve:](DLWTrieRule *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  void *v6; // x21
  void *v7; // x22
  unsigned __int64 v8; // x20

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4
    && objc_msgSend(v4, "length")
    && self->trie
    && (v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "lowercaseString")),
        v7 = objc_msgSend(objc_retainAutorelease(v6), "UTF8String"),
        objc_release(v6),
        v7) )
  {
    v8 = trie_retrieve(self->trie, v7);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v5);
  return v8;
}
