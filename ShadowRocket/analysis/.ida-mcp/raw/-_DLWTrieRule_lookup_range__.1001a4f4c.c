// -[DLWTrieRule lookup:range:] @ 0x1001a4f4c
unsigned __int64 __cdecl -[DLWTrieRule lookup:range:](DLWTrieRule *self, SEL a2, id a3, id *a4)
{
  id v6; // x0
  void *v7; // x19
  trie_ctx_s *trie; // x8
  char *v9; // x23
  unsigned __int64 v10; // x22

  v6 = objc_retain(a3);
  v7 = v6;
  if ( v6 && objc_msgSend(v6, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    trie = self->trie;
    if ( trie
      && trie->var5
      && -[DLWTrieRule domainRules](self, "domainRules")
      && (v9 = (char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String")) != 0 )
    {
      v10 = trie_lookup_domain((int)self->trie, v9);
      if ( v10 )
        *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%.*s"), 0, v9, 0)));
    }
    else
    {
      v10 = 0;
    }
    os_unfair_lock_unlock(&self->_lock);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v7);
  return v10;
}
