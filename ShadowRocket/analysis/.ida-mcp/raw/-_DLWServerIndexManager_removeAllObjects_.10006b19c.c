// -[DLWServerIndexManager removeAllObjects] @ 0x10006b19c
void __cdecl -[DLWServerIndexManager removeAllObjects](DLWServerIndexManager *self, SEL a2)
{
  -[NSMutableDictionary removeAllObjects](self->_ndic, "removeAllObjects");
  -[NSMutableDictionary removeAllObjects](self->_rdic, "removeAllObjects");
  -[NSMutableDictionary removeAllObjects](self->_sdic, "removeAllObjects");
}
