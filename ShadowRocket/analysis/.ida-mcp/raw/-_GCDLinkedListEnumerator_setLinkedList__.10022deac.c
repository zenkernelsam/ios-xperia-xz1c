// -[GCDLinkedListEnumerator setLinkedList:] @ 0x10022deac
void __cdecl -[GCDLinkedListEnumerator setLinkedList:](GCDLinkedListEnumerator *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_linkedList, a3);
}
