// -[_GCDLinkedMapNode .cxx_destruct] @ 0x10022e09c
void __cdecl -[_GCDLinkedMapNode .cxx_destruct](_GCDLinkedMapNode *self, SEL a2)
{
  objc_storeStrong(&self->_value, 0);
  objc_storeStrong(&self->_key, 0);
}
