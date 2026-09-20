// -[GCDLinkedListEnumerator linkedList] @ 0x10022de8c
GCDLinkedListQueue *__cdecl -[GCDLinkedListEnumerator linkedList](GCDLinkedListEnumerator *self, SEL a2)
{
  return (GCDLinkedListQueue *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_linkedList));
}
