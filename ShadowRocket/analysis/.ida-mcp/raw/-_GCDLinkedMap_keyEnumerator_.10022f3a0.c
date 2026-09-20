// -[GCDLinkedMap keyEnumerator] @ 0x10022f3a0
id __cdecl -[GCDLinkedMap keyEnumerator](GCDLinkedMap *self, SEL a2)
{
  return objc_autoreleaseReturnValue(
           -[GCDLinkedMapEnumerator initWithLinkedMap:isKey:](
             objc_alloc(&OBJC_CLASS___GCDLinkedMapEnumerator),
             "initWithLinkedMap:isKey:",
             self->_map,
             1));
}
