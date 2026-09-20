// -[GCDLinkedMapEnumerator .cxx_destruct] @ 0x10022e970
void __cdecl -[GCDLinkedMapEnumerator .cxx_destruct](GCDLinkedMapEnumerator *self, SEL a2)
{
  objc_storeStrong((id *)&self->_currentNode, 0);
  objc_destroyWeak((id *)&self->_linkedMap);
}
