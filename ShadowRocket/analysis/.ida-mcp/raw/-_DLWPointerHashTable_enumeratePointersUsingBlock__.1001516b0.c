// -[DLWPointerHashTable enumeratePointersUsingBlock:] @ 0x1001516b0
void __cdecl -[DLWPointerHashTable enumeratePointersUsingBlock:](DLWPointerHashTable *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, _QWORD); // x19
  char *ptr; // x8
  _QWORD *i; // x20

  v4 = (void (__fastcall **)(id, _QWORD))objc_retain(a3);
  if ( v4 )
  {
    ptr = (char *)self->_set.var0.__ptr_;
    if ( ptr )
    {
      for ( i = ptr + 16; ; v4[2](v4, i[2]) )
      {
        i = (_QWORD *)*i;
        if ( !i )
          break;
      }
    }
  }
  objc_release(v4);
}
