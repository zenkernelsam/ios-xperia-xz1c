// -[GCDLinkedMap removeHeadObject] @ 0x10022ee34
void __cdecl -[GCDLinkedMap removeHeadObject](GCDLinkedMap *self, SEL a2)
{
  _GCDLinkedMap *map; // x0

  map = self->_map;
  if ( map->_head )
  {
    -[_GCDLinkedMap removeNode:](map, "removeNode:");
    ++self->_mutations;
  }
}
