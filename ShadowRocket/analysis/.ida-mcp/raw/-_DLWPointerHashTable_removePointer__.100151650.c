// -[DLWPointerHashTable removePointer:] @ 0x100151650
void __cdecl -[DLWPointerHashTable removePointer:](DLWPointerHashTable *self, SEL a2, void *a3)
{
  void *ptr; // x0
  void *v4; // [xsp+8h] [xbp-8h] BYREF

  v4 = a3;
  ptr = self->_set.var0.__ptr_;
  if ( ptr )
    sub_100151D34(ptr, &v4);
}
