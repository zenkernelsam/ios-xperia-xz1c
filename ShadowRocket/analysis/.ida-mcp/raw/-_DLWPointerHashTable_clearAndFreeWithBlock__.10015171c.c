// -[DLWPointerHashTable clearAndFreeWithBlock:] @ 0x10015171c
void __cdecl -[DLWPointerHashTable clearAndFreeWithBlock:](DLWPointerHashTable *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, _QWORD); // x19
  char *ptr; // x0
  _QWORD *i; // x21

  v4 = (void (__fastcall **)(id, _QWORD))objc_retain(a3);
  ptr = (char *)self->_set.var0.__ptr_;
  if ( ptr )
  {
    if ( v4 )
    {
      for ( i = ptr + 16; ; v4[2](v4, i[2]) )
      {
        i = (_QWORD *)*i;
        if ( !i )
          break;
      }
      ptr = (char *)self->_set.var0.__ptr_;
    }
    sub_100151FD0(ptr);
  }
  objc_release(v4);
}
