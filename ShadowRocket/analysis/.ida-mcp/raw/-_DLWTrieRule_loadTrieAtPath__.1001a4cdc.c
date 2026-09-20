// -[DLWTrieRule loadTrieAtPath:] @ 0x1001a4cdc
bool __cdecl -[DLWTrieRule loadTrieAtPath:](DLWTrieRule *self, SEL a2, id a3)
{
  id v4; // x19
  trie_ctx_s *trie; // x0
  trie_ctx_s *v6; // x0
  int v7; // w21

  v4 = objc_retain(a3);
  trie = self->trie;
  if ( trie )
  {
    trie_free(trie);
    self->trie = 0;
  }
  v6 = (trie_ctx_s *)trie_ctx_new(-[DLWTrieRule setFile:](self, "setFile:", v4));
  self->trie = v6;
  v7 = trie_load((int)v6, (char *)objc_msgSend(objc_retainAutorelease(v4), "fileSystemRepresentation"));
  if ( v7 )
  {
    -[DLWTrieRule setIpRules:](self, "setIpRules:", 0);
    -[DLWTrieRule setDomainRules:](self, "setDomainRules:", 0);
    -[DLWTrieRule setFinalRule:](self, "setFinalRule:", 0);
    trie_free(self->trie);
    self->trie = 0;
    -[DLWTrieRule setDomainRules:](self, "setDomainRules:", 0);
  }
  else
  {
    -[DLWTrieRule setIpRules:](
      self,
      "setIpRules:",
      -[DLWTrieRule trieRetrieve:](self, "trieRetrieve:", CFSTR("*RULE:IP")));
    -[DLWTrieRule setDomainRules:](
      self,
      "setDomainRules:",
      -[DLWTrieRule trieRetrieve:](self, "trieRetrieve:", CFSTR("*RULE:DOMAIN")));
    -[DLWTrieRule setFinalRule:](
      self,
      "setFinalRule:",
      -[DLWTrieRule trieRetrieve:](self, "trieRetrieve:", CFSTR("*FINAL")));
  }
  objc_release(v4);
  return v7 == 0;
}
