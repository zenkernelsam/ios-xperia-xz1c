// _jv_mem_calloc @ 0x1003c5784
void *__fastcall jv_mem_calloc(size_t a1, size_t a2)
{
  void *result; // x0

  if ( !a1 || !a2 )
    sub_1005241E4();
  result = calloc(a1, a2);
  if ( !result )
    sub_1003C571C();
  return result;
}
