// -[DLWTrieRule save:] @ 0x1001a52ec
bool __cdecl -[DLWTrieRule save:](DLWTrieRule *self, SEL a2, id a3)
{
  id v4; // x20
  bool v5; // w21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = -[DLWTrieRule saveTrieWithPath:](self, "saveTrieWithPath:", v4);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  return v5;
}
