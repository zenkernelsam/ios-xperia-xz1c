// -[GCDLinkedListQueue .cxx_destruct] @ 0x10022dd50
void __cdecl -[GCDLinkedListQueue .cxx_destruct](GCDLinkedListQueue *self, SEL a2)
{
  objc_storeStrong((id *)&self->_tail, 0);
  objc_storeStrong((id *)&self->_head, 0);
}
