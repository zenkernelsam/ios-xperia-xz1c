// _jv_mem_alloc @ 0x1003c5700
void *__fastcall jv_mem_alloc(size_t a1)
{
  void *result; // x0

  result = malloc(a1);
  if ( !result )
    sub_1003C571C();
  return result;
}
