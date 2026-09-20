// -[DLWTrieRule retrieve:] @ 0x1001a512c
unsigned __int64 __cdecl -[DLWTrieRule retrieve:](DLWTrieRule *self, SEL a2, id a3)
{
  id v4; // x20
  unsigned __int64 v5; // x21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = -[DLWTrieRule trieRetrieve:](self, "trieRetrieve:", v4);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  return v5;
}
