// -[GCDLinkedMap removeTailObject] @ 0x10022ee6c
void __cdecl -[GCDLinkedMap removeTailObject](GCDLinkedMap *self, SEL a2)
{
  _GCDLinkedMap *map; // x0

  map = self->_map;
  if ( map->_tail )
  {
    -[_GCDLinkedMap removeNode:](map, "removeNode:");
    ++self->_mutations;
  }
}
