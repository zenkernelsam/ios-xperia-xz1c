// -[_DLWDomainTrieNode .cxx_destruct] @ 0x1001d9768
void __cdecl -[_DLWDomainTrieNode .cxx_destruct](_DLWDomainTrieNode *self, SEL a2)
{
  objc_storeStrong(&self->value, 0);
  objc_storeStrong((id *)&self->wildcard, 0);
}
