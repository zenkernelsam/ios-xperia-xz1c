// -[DLWTrieRule loadAtContainer] @ 0x1001a4e84
bool __cdecl -[DLWTrieRule loadAtContainer](DLWTrieRule *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x1
  id v5; // x19
  void *v6; // x22
  void *v7; // x21

  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v3, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "path"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingPathComponent:", CFSTR("rule.trie")));
  objc_release(v6);
  LOBYTE(v6) = -[DLWTrieRule loadTrieAtPath:](self, "loadTrieAtPath:", v7);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v7);
  objc_release(v5);
  return (char)v6;
}
