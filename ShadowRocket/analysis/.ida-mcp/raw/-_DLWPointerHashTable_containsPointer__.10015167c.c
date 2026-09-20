// -[DLWPointerHashTable containsPointer:] @ 0x10015167c
bool __cdecl -[DLWPointerHashTable containsPointer:](DLWPointerHashTable *self, SEL a2, void *a3)
{
  void *ptr; // x0
  void *v5; // [xsp+8h] [xbp-8h] BYREF

  v5 = a3;
  ptr = self->_set.var0.__ptr_;
  if ( ptr )
    LOBYTE(ptr) = sub_100151D68(ptr, &v5) != 0;
  return (char)ptr;
}
