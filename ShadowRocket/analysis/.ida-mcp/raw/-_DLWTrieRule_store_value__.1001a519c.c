// -[DLWTrieRule store:value:] @ 0x1001a519c
bool __cdecl -[DLWTrieRule store:value:](DLWTrieRule *self, SEL a2, id a3, unsigned __int64 a4)
{
  id v6; // x19
  trie_ctx_s *trie; // x23
  void *v8; // x22

  v6 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  if ( self->trie && (unsigned __int64)objc_msgSend(v6, "length") <= 0x3F )
  {
    trie = self->trie;
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
    trie_store_if(trie, objc_msgSend(objc_retainAutorelease(v8), "UTF8String"), a4, 0);
    objc_release(v8);
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
  return 1;
}
