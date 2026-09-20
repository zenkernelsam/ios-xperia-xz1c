// -[_GCDLinkedMap .cxx_destruct] @ 0x10022e58c
void __cdecl -[_GCDLinkedMap .cxx_destruct](_GCDLinkedMap *self, SEL a2)
{
  objc_storeStrong((id *)&self->_tail, 0);
  objc_storeStrong((id *)&self->_head, 0);
}
