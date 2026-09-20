// -[GCDLinkedListQueue objectEnumerator] @ 0x10022dcf8
id __cdecl -[GCDLinkedListQueue objectEnumerator](GCDLinkedListQueue *self, SEL a2)
{
  return objc_autoreleaseReturnValue(
           -[GCDLinkedListEnumerator initWithLinkedList:](
             objc_alloc(&OBJC_CLASS___GCDLinkedListEnumerator),
             "initWithLinkedList:",
             self));
}
