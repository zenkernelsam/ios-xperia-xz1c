// -[GCDLinkedMap count] @ 0x10022f030
unsigned __int64 __cdecl -[GCDLinkedMap count](GCDLinkedMap *self, SEL a2)
{
  return CFDictionaryGetCount(self->_map->_dic);
}
