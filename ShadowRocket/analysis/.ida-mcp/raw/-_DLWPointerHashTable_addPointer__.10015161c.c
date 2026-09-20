// -[DLWPointerHashTable addPointer:] @ 0x10015161c
void __cdecl -[DLWPointerHashTable addPointer:](DLWPointerHashTable *self, SEL a2, void *a3)
{
  void *ptr; // x0
  void *v4; // [xsp+8h] [xbp-8h] BYREF

  v4 = a3;
  if ( a3 )
  {
    ptr = self->_set.var0.__ptr_;
    if ( ptr )
      sub_100151AE4(ptr, &v4, &v4);
  }
}
