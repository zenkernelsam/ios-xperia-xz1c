// _onig_node_new_list @ 0x1003e4644
_QWORD *__fastcall onig_node_new_list(__int64 a1, __int64 a2)
{
  _QWORD *result; // x0

  result = calloc(1u, 0x48u);
  if ( result )
  {
    *(_DWORD *)result = 7;
    result[2] = a1;
    result[3] = a2;
  }
  return result;
}
