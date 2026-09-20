// _onig_get_regex_ext @ 0x1003d4b64
void *__fastcall onig_get_regex_ext(__int64 a1)
{
  void *result; // x0

  result = *(void **)(a1 + 448);
  if ( !result )
  {
    result = calloc(1u, 0x28u);
    if ( result )
      *(_QWORD *)(a1 + 448) = result;
  }
  return result;
}
