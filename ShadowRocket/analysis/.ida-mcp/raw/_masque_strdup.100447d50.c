// _masque_strdup @ 0x100447d50
void *__fastcall masque_strdup(const void *a1)
{
  size_t v2; // x20
  void *v3; // x0

  if ( a1 && (v2 = strlen((const char *)a1), (v3 = malloc(v2 + 1)) != 0) )
    return memcpy(v3, a1, v2 + 1);
  else
    return 0;
}
