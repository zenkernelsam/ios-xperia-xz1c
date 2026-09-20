// _ngtcp2_frame_chain_list_objalloc_del @ 0x100487a40
_QWORD *__fastcall ngtcp2_frame_chain_list_objalloc_del(_QWORD *result, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x21

  if ( result )
  {
    do
    {
      v5 = (_QWORD *)*result;
      ngtcp2_frame_chain_objalloc_del((__int64)result, a2, a3);
      result = v5;
    }
    while ( v5 );
  }
  return result;
}
