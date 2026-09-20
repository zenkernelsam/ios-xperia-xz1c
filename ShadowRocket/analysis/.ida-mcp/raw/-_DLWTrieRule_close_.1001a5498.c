// -[DLWTrieRule close] @ 0x1001a5498
void __cdecl -[DLWTrieRule close](DLWTrieRule *self, SEL a2)
{
  trie_ctx_s *trie; // x0

  os_unfair_lock_lock(&self->_lock);
  trie = self->trie;
  if ( trie )
  {
    trie_free(trie);
    self->trie = 0;
  }
  os_unfair_lock_unlock(&self->_lock);
}
