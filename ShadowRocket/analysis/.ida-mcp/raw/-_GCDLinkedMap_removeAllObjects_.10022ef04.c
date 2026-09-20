// -[GCDLinkedMap removeAllObjects] @ 0x10022ef04
void __cdecl -[GCDLinkedMap removeAllObjects](GCDLinkedMap *self, SEL a2)
{
  ++self->_mutations;
  -[_GCDLinkedMap removeAll](self->_map, "removeAll");
}
