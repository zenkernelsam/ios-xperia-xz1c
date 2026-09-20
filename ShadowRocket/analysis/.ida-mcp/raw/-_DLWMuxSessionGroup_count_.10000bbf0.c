// -[DLWMuxSessionGroup count] @ 0x10000bbf0 size=0x24
unsigned __int64 __cdecl -[DLWMuxSessionGroup count](DLWMuxSessionGroup *self, SEL a2)
{
  if ( self->_isSingleMode )
    return self->_session != 0;
  else
    return -[GCDLinkedMap count](self->_map, "count");
}