// _block_free @ 0x1003b8bc0
_QWORD *__fastcall block_free(_QWORD *result)
{
  _QWORD *v1; // x19

  if ( result )
  {
    do
    {
      v1 = (_QWORD *)*result;
      sub_1003B8DC4(result);
      result = v1;
    }
    while ( v1 );
  }
  return result;
}
