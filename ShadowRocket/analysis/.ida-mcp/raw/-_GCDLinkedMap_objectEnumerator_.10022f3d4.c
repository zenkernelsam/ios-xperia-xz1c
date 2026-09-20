// -[GCDLinkedMap objectEnumerator] @ 0x10022f3d4
id __cdecl -[GCDLinkedMap objectEnumerator](GCDLinkedMap *self, SEL a2)
{
  return objc_autoreleaseReturnValue(
           -[GCDLinkedMapEnumerator initWithLinkedMap:isKey:](
             objc_alloc(&OBJC_CLASS___GCDLinkedMapEnumerator),
             "initWithLinkedMap:isKey:",
             self->_map,
             0));
}
