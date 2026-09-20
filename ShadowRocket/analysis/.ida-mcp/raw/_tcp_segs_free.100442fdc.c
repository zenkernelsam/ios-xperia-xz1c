// _tcp_segs_free @ 0x100442fdc
_QWORD *__fastcall tcp_segs_free(_QWORD *result)
{
  _QWORD *v1; // x19

  if ( result )
  {
    do
    {
      v1 = (_QWORD *)*result;
      tcp_seg_free();
      result = v1;
    }
    while ( v1 );
  }
  return result;
}
