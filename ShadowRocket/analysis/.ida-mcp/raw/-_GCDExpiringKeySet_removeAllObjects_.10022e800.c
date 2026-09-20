// -[GCDExpiringKeySet removeAllObjects] @ 0x10022e800
void __cdecl -[GCDExpiringKeySet removeAllObjects](GCDExpiringKeySet *self, SEL a2)
{
  -[_GCDLinkedMap removeAll](self->_map, "removeAll");
}
