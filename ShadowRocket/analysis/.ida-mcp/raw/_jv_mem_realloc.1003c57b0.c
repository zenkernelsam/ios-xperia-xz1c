// _jv_mem_realloc @ 0x1003c57b0
void *__fastcall jv_mem_realloc(void *a1, size_t a2)
{
  void *result; // x0

  result = realloc(a1, a2);
  if ( !result )
    sub_1003C571C();
  return result;
}
