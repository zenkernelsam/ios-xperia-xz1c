// -[GCDLinkedListNode .cxx_destruct] @ 0x10022d23c
void __cdecl -[GCDLinkedListNode .cxx_destruct](GCDLinkedListNode *self, SEL a2)
{
  objc_storeStrong((id *)&self->_next, 0);
  objc_storeStrong(&self->_value, 0);
}
