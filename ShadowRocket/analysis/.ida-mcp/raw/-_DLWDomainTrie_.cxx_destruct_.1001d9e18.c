// -[DLWDomainTrie .cxx_destruct] @ 0x1001d9e18
void __cdecl -[DLWDomainTrie .cxx_destruct](DLWDomainTrie *self, SEL a2)
{
  objc_storeStrong((id *)&self->_empty, 0);
  objc_storeStrong(&self->_root, 0);
  objc_storeStrong((id *)&self->_wildcards, 0);
  objc_storeStrong((id *)&self->_lru, 0);
}
