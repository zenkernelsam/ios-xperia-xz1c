// -[DLWTrieRule initEmptyTrieRule] @ 0x1001a4c80
id __cdecl -[DLWTrieRule initEmptyTrieRule](DLWTrieRule *self, SEL a2)
{
  DLWTrieRule *v2; // x0
  DLWTrieRule *v3; // x19

  v2 = -[DLWTrieRule init](self, "init");
  v3 = v2;
  if ( v2 )
  {
    os_unfair_lock_lock(&v2->_lock);
    v3->trie = (trie_ctx_s *)trie_ctx_new();
    os_unfair_lock_unlock(&v3->_lock);
  }
  return v3;
}
