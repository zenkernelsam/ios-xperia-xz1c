// -[DLWPointerHashTable count] @ 0x1001517f4
unsigned __int64 __cdecl -[DLWPointerHashTable count](DLWPointerHashTable *self, SEL a2)
{
  _QWORD *ptr; // x8

  ptr = self->_set.var0.__ptr_;
  if ( ptr )
    return ptr[3];
  else
    return 0;
}
