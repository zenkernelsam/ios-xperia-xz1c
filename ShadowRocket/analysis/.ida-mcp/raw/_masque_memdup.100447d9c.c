// _masque_memdup @ 0x100447d9c
void *__fastcall masque_memdup(const void *a1, size_t __size)
{
  void *v4; // x0

  if ( a1 && __size && (v4 = malloc(__size)) != 0 )
    return memcpy(v4, a1, __size);
  else
    return 0;
}
