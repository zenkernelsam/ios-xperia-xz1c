// -[DLWPointerHashTable clearAndFree] @ 0x100151798
void __cdecl -[DLWPointerHashTable clearAndFree](DLWPointerHashTable *self, SEL a2)
{
  _QWORD *ptr; // x0
  __int64 **v4; // x20

  ptr = self->_set.var0.__ptr_;
  if ( ptr )
  {
    v4 = (__int64 **)ptr[2];
    if ( v4 )
    {
      do
      {
        free(v4[2]);
        v4 = (__int64 **)*v4;
      }
      while ( v4 );
      ptr = self->_set.var0.__ptr_;
    }
    sub_100151FD0(ptr);
  }
}
