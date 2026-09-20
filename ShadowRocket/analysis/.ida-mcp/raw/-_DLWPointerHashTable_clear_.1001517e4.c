// -[DLWPointerHashTable clear] @ 0x1001517e4
void __cdecl -[DLWPointerHashTable clear](DLWPointerHashTable *self, SEL a2)
{
  void *ptr; // x0

  ptr = self->_set.var0.__ptr_;
  if ( ptr )
    sub_100151FD0(ptr);
}
