// -[GCDLinkedListEnumerator .cxx_destruct] @ 0x10022dee4
void __cdecl -[GCDLinkedListEnumerator .cxx_destruct](GCDLinkedListEnumerator *self, SEL a2)
{
  objc_storeStrong((id *)&self->_currentNode, 0);
  objc_destroyWeak((id *)&self->_linkedList);
}
