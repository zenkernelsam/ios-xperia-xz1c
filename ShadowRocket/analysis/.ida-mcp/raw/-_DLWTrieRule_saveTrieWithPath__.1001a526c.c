// -[DLWTrieRule saveTrieWithPath:] @ 0x1001a526c
bool __cdecl -[DLWTrieRule saveTrieWithPath:](DLWTrieRule *self, SEL a2, id a3)
{
  id v4; // x19
  trie_ctx_s *trie; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    trie = self->trie;
    if ( trie )
      LOBYTE(trie) = (int)trie_save(trie, objc_msgSend(objc_retainAutorelease(v4), "fileSystemRepresentation")) >= 0;
  }
  else
  {
    LOBYTE(trie) = 0;
  }
  objc_release(v4);
  return (char)trie;
}
